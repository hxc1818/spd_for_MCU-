// Dumps the Generator category tables and seeded draw traces.
//
// Compiled against the UNMODIFIED upstream Generator.java (see
// gen_generator_golden.py, which generates the stubs for the item classes it
// imports). The traces record the selected class name plus one probe Long()
// after each call: the probe is what makes an RNG-order divergence visible
// even when two implementations happen to pick the same item.
//
// DO NOT EDIT the output by hand; regenerate with:
//   python tests/levelgen/java/gen_generator_golden.py --src <JAVA_TREE>

import com.shatteredpixel.shatteredpixeldungeon.Dungeon;
import com.shatteredpixel.shatteredpixeldungeon.items.Generator;
import com.shatteredpixel.shatteredpixeldungeon.items.Item;
import com.watabou.utils.Random;

public class GenGeneratorGolden {

	static int bits(float f) {
		return Float.floatToIntBits(f);
	}

	static void dump(StringBuilder sb, String tag, float[] a) {
		sb.append(tag);
		if (a == null) {
			sb.append(" null\n");
			return;
		}
		for (float v : a) {
			sb.append(' ').append(bits(v));
		}
		sb.append('\n');
	}

	static void begin(StringBuilder sb, String tag, int depth) {
		Random.resetGenerators();
		Random.pushGenerator(0x5EEDL);
		Dungeon.depth = depth;
		Generator.fullReset();
		sb.append(tag).append(" DEPTH ").append(depth).append('\n');
	}

	static void line(StringBuilder sb, int i, Item item) {
		sb.append("DRAW ").append(i).append(' ')
			.append(item.getClass().getName()).append(' ')
			.append(Random.Long()).append('\n');
	}

	static void traceRandom(StringBuilder sb, int depth, int count) {
		begin(sb, "TRACE_RANDOM", depth);
		for (int i = 0; i < count; i++) {
			line(sb, i, Generator.random());
		}
	}

	static void traceDefaults(StringBuilder sb, int depth, int count) {
		begin(sb, "TRACE_DEFAULTS", depth);
		for (int i = 0; i < count; i++) {
			line(sb, i, Generator.randomUsingDefaults());
		}
	}

	static void traceMixed(StringBuilder sb, int depth, int count) {
		begin(sb, "TRACE_MIXED", depth);
		for (int i = 0; i < count; i++) {
			Item item;
			switch (i % 5) {
				case 0: item = Generator.randomArmor(); break;
				case 1: item = Generator.randomWeapon(); break;
				case 2: item = Generator.randomMissile(); break;
				case 3: item = Generator.randomUsingDefaults(); break;
				default: item = Generator.random(Generator.Category.POTION); break;
			}
			line(sb, i, item);
		}
	}

	public static void main(String[] args) {
		StringBuilder sb = new StringBuilder();
		sb.append("# Generator golden for tests/levelgen/test_generator.cpp.\n");
		sb.append("# Generated from the UNMODIFIED upstream Generator.java -- ")
			.append("do not edit by hand.\n");

		for (Generator.Category cat : Generator.Category.values()) {
			sb.append("CATEGORY ").append(cat.ordinal()).append(' ')
				.append(cat.name()).append(' ').append(bits(cat.firstProb))
				.append(' ').append(bits(cat.secondProb)).append(' ')
				.append(cat.superClass.getName()).append('\n');
			sb.append("CLASSCOUNT ").append(cat.classes.length).append('\n');
			for (Class<?> c : cat.classes) {
				sb.append("CLASS ").append(c.getName()).append('\n');
			}
			dump(sb, "PROBS", cat.probs);
			dump(sb, "DEFAULTS", cat.defaultProbs);
			dump(sb, "DEFAULTS2", cat.defaultProbs2);
			dump(sb, "TOTAL", cat.defaultProbsTotal);
		}

		int[] depths = {1, 6, 11, 16, 21};
		for (int d : depths) {
			traceRandom(sb, d, 30);
		}
		for (int d : depths) {
			traceDefaults(sb, d, 20);
		}
		for (int d : depths) {
			traceMixed(sb, d, 30);
		}

		System.out.print(sb);
	}
}
