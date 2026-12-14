// Tests for the noosa Group / Gizmo lifecycle port.
//
// WHAT THIS PINS
//  1. Holes: erase() nulls the slot but keeps length; add() reuses the first
//     hole; remove() shifts and decrements length. This is the Java
//     ArrayList-with-nulls contract that sprite recycling depends on.
//  2. update() visits only members with exists && active, in list order.
//  3. draw() visits only members with exists && isVisible(), which includes
//     the parent-chain visibility rule.
//  4. kill() propagates to existing members; revive() does not.
//  5. addToBack/addToFront/bringToFront/sendToBack ordering, including the
//     quirky addToFront hole scan (copied from Java).
//  6. destroy() destroys members and empties the group; parent links are
//     cleared.
//  7. countLiving/countDead/recycle/replace/clear.

#include <cstdio>
#include <string>
#include <vector>

#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/Group.h"

using spd::game::com::watabou::noosa::Gizmo;
using spd::game::com::watabou::noosa::Group;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

std::vector<std::string> g_log;

class Probe : public Gizmo {
public:
	explicit Probe(const char* name) : name_(name) {}
	std::string name_;

	void update() override { g_log.push_back("update:" + name_); }
	void draw() override { g_log.push_back("draw:" + name_); }
	void destroy() override {
		g_log.push_back("destroy:" + name_);
		Gizmo::destroy();
	}
};

spd::Ref<Probe> probe(const char* name) {
	return spd::makeRef<Probe>(name);
}

}  // namespace

int main() {
	// ---------------------------------------------------------------- 1
	{
		Group group;
		auto a = probe("a");
		auto b = probe("b");

		check(group.add(a) == a, "add returns the member");
		checkEq(group.length, 1, "add: length 1");
		check(a->parent == &group, "add sets parent");

		group.add(a);
		checkEq(group.length, 1, "adding twice does not duplicate");

		group.add(b);
		checkEq(group.length, 2, "add second: length 2");

		group.erase(a.get());
		checkEq(group.length, 2, "erase keeps length (hole)");
		check(!group.get(0), "erase leaves a null hole");
		check(a->parent == nullptr, "erase clears parent");

		auto c = probe("c");
		group.add(c);
		checkEq(group.length, 2, "add after erase reuses the hole");
		check(group.get(0) == c, "hole was reused at index 0");

		group.remove(b.get());
		checkEq(group.length, 1, "remove decrements length");
		check(b->parent == nullptr, "remove clears parent");
	}

	// ---------------------------------------------------------------- 2
	{
		Group group;
		auto a = probe("a");
		auto b = probe("b");
		auto c = probe("c");
		group.add(a);
		group.add(b);
		group.add(c);

		b->active = false;
		c->exists = false;
		g_log.clear();
		group.update();
		check(g_log.size() == 1 && g_log[0] == "update:a",
		      "update skips inactive and non-existing members");

		// Nested group: an inactive child group is skipped entirely.
		auto child = spd::makeRef<Group>();
		auto d = probe("d");
		child->add(d);
		child->active = false;
		group.add(child);
		g_log.clear();
		group.update();
		check(g_log.size() == 1 && g_log[0] == "update:a",
		      "inactive child group is not updated");
	}

	// ---------------------------------------------------------------- 3
	{
		Group group;
		auto a = probe("a");
		auto b = probe("b");
		group.add(a);
		group.add(b);

		b->visible = false;
		g_log.clear();
		group.draw();
		check(g_log.size() == 1 && g_log[0] == "draw:a",
		      "draw skips invisible members");

		group.visible = false;
		g_log.clear();
		group.draw();
		check(g_log.empty(), "invisible parent hides visible children");
		group.visible = true;

		// active does NOT gate draw (Java checks exists && isVisible only).
		b->visible = true;
		b->active = false;
		g_log.clear();
		group.draw();
		check(g_log.size() == 2, "draw ignores active");
	}

	// ---------------------------------------------------------------- 4
	{
		Group group;
		auto a = probe("a");
		auto b = probe("b");
		group.add(a);
		group.add(b);
		b->exists = false;

		group.kill();
		check(!group.alive && !group.exists, "kill kills the group");
		check(!a->alive && !a->exists, "kill propagates to existing members");
		check(b->alive && !b->exists, "kill skips members that do not exist");

		group.revive();
		check(group.alive && group.exists, "revive restores the group");
		check(!a->alive, "revive does not revive members");
	}

	// ---------------------------------------------------------------- 5
	{
		Group group;
		auto a = probe("a");
		auto b = probe("b");
		auto c = probe("c");
		group.add(a);
		group.add(b);

		group.addToBack(c);
		check(group.get(0) == c, "addToBack inserts at index 0");
		checkEq(group.length, 3, "addToBack increments length");

		group.bringToFront(a.get());
		check(group.get(2) == a, "bringToFront moves to the end");

		group.sendToBack(b.get());
		check(group.get(0) == b, "sendToBack moves to index 0");

		// addToFront's Java hole scan: only a leading run of holes is reused.
		Group other;
		auto x = probe("x");
		auto y = probe("y");
		other.add(x);
		other.add(y);
		other.erase(x.get());
		other.erase(y.get());
		checkEq(other.length, 2, "two holes, length still 2");
		auto z = probe("z");
		other.addToFront(z);
		check(other.get(0) == z, "addToFront reuses the leading hole");
		checkEq(other.length, 2, "addToFront reuse keeps length");
	}

	// ---------------------------------------------------------------- 6
	{
		Group group;
		auto a = probe("a");
		auto b = probe("b");
		group.add(a);
		group.add(b);

		g_log.clear();
		group.destroy();
		checkEq(group.length, 0, "destroy empties the group");
		check(g_log.size() == 2, "destroy destroys each member");
		check(a->parent == nullptr && b->parent == nullptr,
		      "destroy clears member parent links");

		group.update();
		group.draw();
		checkEq(group.length, 0, "update/draw after destroy are no-ops");
	}

	// ---------------------------------------------------------------- 7
	{
		Group group;
		auto a = probe("a");
		auto b = probe("b");
		auto c = probe("c");
		group.add(a);
		group.add(b);
		group.add(c);

		b->kill();
		checkEq(group.countLiving(), 2, "countLiving");
		checkEq(group.countDead(), 1, "countDead");

		check(group.recycle() == b, "recycle returns the first dead member");

		auto d = probe("d");
		group.replace(c.get(), d);
		check(c->parent == nullptr, "replace clears the old parent");
		check(d->parent == &group, "replace sets the new parent");
		check(group.get(2) == d, "replace keeps the index");

		group.clear();
		checkEq(group.length, 0, "clear empties");
		check(a->parent == nullptr && b->parent == nullptr && d->parent == nullptr,
		      "clear clears parents");
	}

	// ---------------------------------------------------------------- order
	{
		Group group;
		auto a = probe("a");
		auto b = probe("b");
		group.add(a);
		group.add(b);
		g_log.clear();
		group.update();
		check(g_log.size() == 2 && g_log[0] == "update:a" && g_log[1] == "update:b",
		      "update order follows member order");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("group: all %d checks passed\n", g_checks);
	return 0;
}
