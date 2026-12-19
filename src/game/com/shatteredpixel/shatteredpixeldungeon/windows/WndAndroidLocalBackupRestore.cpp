// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndAndroidLocalBackupRestore.
// See WndAndroidLocalBackupRestore.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndAndroidLocalBackupRestore.h"

#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Journal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndHardNotification.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Messages.get(this, ...) chain: WndAndroidLocalBackupRestore -> Window ->
// Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndBackupClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows."
    "WndAndroidLocalBackupRestore",
    &kWindowClass};

// Java's anonymous WndHardNotification for the backup confirmation.
class BackupConfirm : public WndHardNotification {
public:
	explicit BackupConfirm(const std::string& folder)
	    : WndHardNotification(
	          ui::get(ui::Icons::INFO),
	          messages::Messages::get(&kWndBackupClass, "title").str(),
	          messages::Messages::get(&kWndBackupClass, "backup_confirm_body")
	              .str(),
	          messages::Messages::get(&kWndBackupClass, "backup").str(), 3),
	      folder_(folder) {}

	void buttonPressed() override {
		// TODO(platform file IO): Java writes backup.dat through
		// Game.platform.writeExternalDataFile(backupFolder, "backup.dat"),
		// bundling rankings/hall/badges/journal. The external-folder file
		// API is not ported; FileUtils alone cannot reach it.
		(void)folder_;
	}

	void onBackPressed() override {
		// Java: hide(); -- always possible to back out.
		hide();
	}

private:
	std::string folder_;
};

// Java's anonymous WndHardNotification for the restore confirmation.
class RestoreConfirm : public WndHardNotification {
public:
	explicit RestoreConfirm(const std::string& folder)
	    : WndHardNotification(
	          ui::get(ui::Icons::WARNING),
	          messages::Messages::get(&kWndBackupClass, "title").str(),
	          messages::Messages::get(&kWndBackupClass, "restore_confirm_body")
	              .str(),
	          messages::Messages::get(&kWndBackupClass, "restore").str(), 3),
	      folder_(folder) {}

	void buttonPressed() override {
		// TODO(platform file IO): Java reads backup.dat, deletes every
		// saved game, restores rankings/badges/journal and switches to the
		// title scene. The external-folder file API and the scene switch
		// are not ported.
		(void)folder_;
	}

	void onBackPressed() override {
		hide();
	}

private:
	std::string folder_;
};

void showWindow(const spd::Ref<ui::Window>& window) {
	// Java: ShatteredPixelDungeon.scene().addToFront(...). The active game
	// scene is the port's window host; without one there is nowhere to show.
	if (scenes::GameScene::scene != nullptr) {
		scenes::GameScene::show(window);
	}
}

}  // namespace

void WndAndroidLocalBackupRestore::setBackupFolderProvider(
    BackupFolderProvider provider) {
	backupFolderProvider_ = provider;
}

// Port-only: Java's
//   folderName = folderName.substring(folderName.indexOf("%3A")+3);
//   folderName = folderName.replaceAll("%20", " ");
std::string WndAndroidLocalBackupRestore::normalizeFolderName(
    const std::string& uri) {
	// Java indexOf returns -1 when absent; -1 + 3 == 2, which the unsigned
	// substring reproduces exactly.
	const size_t found = uri.find("%3A");
	const int index = found == std::string::npos ? -1 : static_cast<int>(found);
	std::string name = uri.substr(static_cast<size_t>(index + 3));

	std::string out;
	out.reserve(name.size());
	for (size_t i = 0; i < name.size();) {
		if (name.compare(i, 3, "%20") == 0) {
			out += ' ';
			i += 3;
		} else {
			out += name[i];
			++i;
		}
	}
	return out;
}

// Java: public WndAndroidLocalBackupRestore()
WndAndroidLocalBackupRestore::WndAndroidLocalBackupRestore() : Window() {
	// Java: Rankings.INSTANCE.load();
	//       Badges.loadGlobal();
	//       Journal.loadGlobal();
	Rankings::INSTANCE.load();
	Badges::loadGlobal();
	journal::Journal::loadGlobal();

	// Java: int width = PixelScene.landscape() ? WIDTH_L : WIDTH_P;
	const int width =
	    scenes::PixelScene::landscape() ? WIDTH_L : WIDTH_P;

	// Java: IconTitle tfTitle = new IconTitle(
	//           Icons.DATA.get(), Messages.get(this, "title") );
	//       tfTitle.setRect(0, 0, width, 0);
	//       add(tfTitle);
	spd::Ref<IconTitle> tfTitle = spd::makeRef<IconTitle>(
	    ui::get(ui::Icons::DATA),
	    messages::Messages::get(&kWndBackupClass, "title").str());
	tfTitle->setRect(0.0f, 0.0f, static_cast<float>(width), 0.0f);
	add(tfTitle);

	// Java: float pos = tfTitle.bottom() + 2*MARGIN;
	float pos = tfTitle->bottom() + 2.0f * static_cast<float>(MARGIN);

	// Java: final String backupFolder =
	//           Game.platform.getExternalDataFolder("");
	const char* folderRaw =
	    backupFolderProvider_ != nullptr ? backupFolderProvider_() : nullptr;

	if (folderRaw == nullptr) {
		// Java: RenderedTextBlock tfMesage =
		//           PixelScene.renderTextBlock( 6 );
		//       tfMesage.text(Messages.get(this, "intro_body"), width);
		//       tfMesage.setPos( 0, pos );
		//       add( tfMesage );
		//       pos = tfMesage.bottom() + 2*MARGIN;
		spd::Ref<ui::RenderedTextBlock> tfMesage =
		    spd::makeRef<ui::RenderedTextBlock>(6);
		tfMesage->text(
		    messages::Messages::get(&kWndBackupClass, "intro_body").str(),
		    width);
		tfMesage->setPos(0.0f, pos);
		add(tfMesage);
		pos = tfMesage->bottom() + 2.0f * static_cast<float>(MARGIN);

		// Java: RedButton btnCreateFolder = new RedButton(
		//           Messages.get(this, "assign_folder")) { onClick() {
		//               Game.platform.createExternalDataFolder(...) } };
		//       btnCreateFolder.setRect(0, pos, width, BUTTON_HEIGHT);
		//       add( btnCreateFolder );
		//       pos += BUTTON_HEIGHT;
		spd::Ref<ui::RedButton> btnCreateFolder = ui::RedButton::create(
		    messages::Messages::get(&kWndBackupClass, "assign_folder")
		        .str());
		btnCreateFolder->setOnClick([]() {
			// TODO(platform file IO): createExternalDataFolder(
			//     "Shattered Backups", callback) is platform support that
			//     is not ported.
		});
		btnCreateFolder->setRect(0.0f, pos, static_cast<float>(width),
		                         static_cast<float>(BUTTON_HEIGHT));
		add(btnCreateFolder);
		pos += static_cast<float>(BUTTON_HEIGHT);
	} else {
		// Java: String folderName = backupFolder;
		//       folderName = normalizeFolderName(folderName);
		const std::string folderName = normalizeFolderName(folderRaw);

		// Java: String message = Messages.get(this, "main_body", folderName);
		const std::string message =
		    messages::Messages::get(&kWndBackupClass, "main_body", folderName)
		        .str();

		// Java: RenderedTextBlock tfMesage =
		//           PixelScene.renderTextBlock( 6 );
		//       tfMesage.text(message, width);
		//       tfMesage.setPos( 0, pos );
		//       add( tfMesage );
		//       pos = tfMesage.bottom() + 2*MARGIN;
		spd::Ref<ui::RenderedTextBlock> tfMesage =
		    spd::makeRef<ui::RenderedTextBlock>(6);
		tfMesage->text(message, width);
		tfMesage->setPos(0.0f, pos);
		add(tfMesage);
		pos = tfMesage->bottom() + 2.0f * static_cast<float>(MARGIN);

		// Java: RedButton btnBackup = new RedButton(
		//           Messages.get(this, "backup")) { onClick() {
		//               ...addToFront(new WndHardNotification(...)) } };
		//       btnBackup.setRect(0, pos, width, BUTTON_HEIGHT);
		//       add( btnBackup );
		//       pos += BUTTON_HEIGHT + MARGIN;
		spd::Ref<ui::RedButton> btnBackup = ui::RedButton::create(
		    messages::Messages::get(&kWndBackupClass, "backup").str());
		btnBackup->setOnClick([folderName]() {
			showWindow(spd::makeRef<BackupConfirm>(folderName));
		});
		btnBackup->setRect(0.0f, pos, static_cast<float>(width),
		                   static_cast<float>(BUTTON_HEIGHT));
		add(btnBackup);
		pos += static_cast<float>(BUTTON_HEIGHT + MARGIN);

		// Java: RedButton btnRestore = new RedButton(
		//           Messages.get(this, "restore")) { onClick() {
		//               ...read backup.dat and addToFront(
		//                   new WndHardNotification(...)) } };
		//       btnRestore.setRect(0, pos, width, BUTTON_HEIGHT);
		//       add( btnRestore );
		//       pos += BUTTON_HEIGHT;
		spd::Ref<ui::RedButton> btnRestore = ui::RedButton::create(
		    messages::Messages::get(&kWndBackupClass, "restore").str());
		btnRestore->setOnClick([folderName]() {
			showWindow(spd::makeRef<RestoreConfirm>(folderName));
		});
		btnRestore->setRect(0.0f, pos, static_cast<float>(width),
		                    static_cast<float>(BUTTON_HEIGHT));
		add(btnRestore);
		pos += static_cast<float>(BUTTON_HEIGHT);
	}

	// Java: resize( width, (int)pos );
	resize(width, static_cast<int>(pos));
}

namespace {

const bool kRegisteredWndAndroidLocalBackupRestore = SPD_REGISTER_WINDOW(
	WndAndroidLocalBackupRestore::JAVA_NAME, WndAndroidLocalBackupRestore);

}  // namespace

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
