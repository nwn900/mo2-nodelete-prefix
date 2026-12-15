// Integration test host: loads the real plugin DLL through QPluginLoader and
// drives dialogs with the same class names and child object names as MO2's
// installer_quick SimpleInstallDialog, installer_fomod FomodInstallerDialog,
// and installer_manual InstallDialog.

#include "fake_fomod_installer_dialog.h"
#include "fake_manual_install_dialog.h"
#include "fake_simple_install_dialog.h"
#include "iplugin.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QGroupBox>
#include <QPluginLoader>
#include <QPushButton>
#include <QTextStream>
#include <QTimer>
#include <QWidget>

#include <functional>
#include <memory>

namespace {

int g_checks = 0;
int g_failures = 0;

void checkTrue(bool condition, const QString& label)
{
  ++g_checks;
  if (!condition) {
    ++g_failures;
    QTextStream(stderr) << "FAIL: " << label << "\n";
  }
}

void checkEqual(const QString& actual, const QString& expected, const QString& label)
{
  ++g_checks;
  if (actual != expected) {
    ++g_failures;
    QTextStream(stderr) << "FAIL: " << label << "\n  expected: [" << expected
                        << "]\n  actual:   [" << actual << "]\n";
  }
}

template <typename DialogT>
void whenDialogOfTypeOpen(std::function<void(DialogT*)> action, const QString& kind)
{
  auto* timer = new QTimer(QCoreApplication::instance());
  auto attempts = std::make_shared<int>(0);
  timer->setInterval(5);
  QObject::connect(timer, &QTimer::timeout, QCoreApplication::instance(),
                   [timer, attempts, action, kind]() {
                     if (++(*attempts) > 400) {
                       timer->stop();
                       timer->deleteLater();
                       checkTrue(false, kind + QStringLiteral(" dialog became visible"));
                       for (QWidget* widget : QApplication::topLevelWidgets()) {
                         if (auto* dialog = qobject_cast<QDialog*>(widget)) {
                           dialog->reject();
                         }
                       }
                       return;
                     }

                     for (QWidget* widget : QApplication::topLevelWidgets()) {
                       auto* dialog = qobject_cast<DialogT*>(widget);
                       if (dialog == nullptr || !dialog->isVisible()) {
                         continue;
                       }
                       timer->stop();
                       timer->deleteLater();
                       action(dialog);
                       return;
                     }
                   });
  timer->start();
}

// Runs action once the modal dialog is visible. The dialog is opened by
// dialog.exec() immediately after this call.
void whenDialogOpen(std::function<void(SimpleInstallDialog*)> action)
{
  whenDialogOfTypeOpen<SimpleInstallDialog>(action, QStringLiteral("Quick Install"));
}

void whenFomodDialogOpen(std::function<void(FomodInstallerDialog*)> action)
{
  whenDialogOfTypeOpen<FomodInstallerDialog>(action, QStringLiteral("FOMOD Installer"));
}

void whenManualDialogOpen(std::function<void(InstallDialog*)> action)
{
  whenDialogOfTypeOpen<InstallDialog>(action, QStringLiteral("Manual Install"));
}

void testToggleAddsPrefixAndAcceptedName()
{
  const QString preset = QStringLiteral("Example Mod");
  QString beforeToggle;
  QString afterOn;
  QString afterOff;
  QString toggleText;
  QString toggleTip;
  bool toggleWasVisible = false;
  bool toggleWasUnchecked = false;

  SimpleInstallDialog dialog(preset);
  whenDialogOpen([&](SimpleInstallDialog* open) {
    auto* combo = open->findChild<QComboBox*>(QStringLiteral("nameCombo"));
    auto* toggle =
        open->findChild<QCheckBox*>(QStringLiteral("nodeletePrefixToggle"));
    auto* ok = open->findChild<QPushButton*>(QStringLiteral("okBtn"));
    checkTrue(combo != nullptr, QStringLiteral("nameCombo found"));
    checkTrue(toggle != nullptr, QStringLiteral("toggle added to dialog"));
    checkTrue(ok != nullptr, QStringLiteral("okBtn found"));
    if (combo == nullptr || toggle == nullptr || ok == nullptr) {
      open->reject();
      return;
    }

    toggleWasVisible = toggle->isVisible();
    toggleWasUnchecked = !toggle->isChecked();
    toggleText = toggle->text();
    toggleTip = toggle->toolTip();
    beforeToggle = combo->currentText();

    toggle->setChecked(true);
    afterOn = combo->currentText();

    toggle->setChecked(false);
    afterOff = combo->currentText();

    // Toggling back on and then typing a different name must still result in
    // the prefix on OK.
    toggle->setChecked(true);
    combo->setEditText(QStringLiteral("Edited after toggle"));
    ok->click();
  });

  const int rc = dialog.exec();
  checkEqual(QString::number(rc), QString::number(QDialog::Accepted),
             QStringLiteral("checking the toggle and clicking OK accepts"));
  checkTrue(toggleWasVisible, QStringLiteral("toggle is visible inside the dialog"));
  checkTrue(toggleWasUnchecked, QStringLiteral("toggle starts unchecked"));
  checkEqual(toggleText, QStringLiteral("Add [NoDelete] prefix"),
             QStringLiteral("toggle label"));
  checkTrue(toggleTip.contains(QStringLiteral("\"[NoDelete] \"")),
            QStringLiteral("tooltip documents the exact prefix with space"));
  checkEqual(beforeToggle, preset, QStringLiteral("name is unchanged before toggling"));
  checkEqual(afterOn, QStringLiteral("[NoDelete] Example Mod"),
             QStringLiteral("toggling on adds [NoDelete] plus space"));
  checkEqual(afterOff, preset, QStringLiteral("toggling off removes the prefix"));
  checkEqual(dialog.getName(), QStringLiteral("[NoDelete] Edited after toggle"),
             QStringLiteral("checked toggle is applied to an edited name on OK"));
  checkTrue(!dialog.manualRequested(), QStringLiteral("OK is not the Manual path"));
}

void testToggleOffLeavesOriginalName()
{
  QString afterOn;
  QString afterOff;

  SimpleInstallDialog dialog(QStringLiteral("SkyUI 5.2"));
  whenDialogOpen([&](SimpleInstallDialog* open) {
    auto* combo = open->findChild<QComboBox*>(QStringLiteral("nameCombo"));
    auto* toggle =
        open->findChild<QCheckBox*>(QStringLiteral("nodeletePrefixToggle"));
    auto* ok = open->findChild<QPushButton*>(QStringLiteral("okBtn"));
    if (combo == nullptr || toggle == nullptr || ok == nullptr) {
      checkTrue(false, QStringLiteral("controls present in toggle-off test"));
      open->reject();
      return;
    }

    toggle->setChecked(true);
    afterOn = combo->currentText();
    toggle->setChecked(false);
    afterOff = combo->currentText();
    ok->click();
  });

  const int rc = dialog.exec();
  checkEqual(QString::number(rc), QString::number(QDialog::Accepted),
             QStringLiteral("toggle-off dialog accepted"));
  checkEqual(afterOn, QStringLiteral("[NoDelete] SkyUI 5.2"),
             QStringLiteral("toggle-on name in toggle-off test"));
  checkEqual(afterOff, QStringLiteral("SkyUI 5.2"),
             QStringLiteral("toggle-off restores original name"));
  checkEqual(dialog.getName(), QStringLiteral("SkyUI 5.2"),
             QStringLiteral("accepted name after toggling on and off"));
}

void testExistingPrefixNotDuplicatedAndManualHonorsToggle()
{
  QString afterOn;

  SimpleInstallDialog dialog(QStringLiteral("[NoDelete] Existing Mod"));
  whenDialogOpen([&](SimpleInstallDialog* open) {
    auto* combo = open->findChild<QComboBox*>(QStringLiteral("nameCombo"));
    auto* toggle =
        open->findChild<QCheckBox*>(QStringLiteral("nodeletePrefixToggle"));
    auto* manual = open->findChild<QPushButton*>(QStringLiteral("manualBtn"));
    if (combo == nullptr || toggle == nullptr || manual == nullptr) {
      checkTrue(false, QStringLiteral("controls present in manual-path test"));
      open->reject();
      return;
    }

    toggle->setChecked(true);
    afterOn = combo->currentText();

    // A checked toggle is honored on the Manual path too, even after editing.
    combo->setEditText(QStringLiteral("Changed name"));
    manual->click();
  });

  const int rc = dialog.exec();
  checkEqual(QString::number(rc), QString::number(QDialog::Rejected),
             QStringLiteral("Manual button rejects the quick dialog"));
  checkEqual(afterOn, QStringLiteral("[NoDelete] Existing Mod"),
             QStringLiteral("existing [NoDelete] prefix is not duplicated"));
  checkTrue(dialog.manualRequested(), QStringLiteral("Manual path was requested"));
  checkEqual(dialog.getName(), QStringLiteral("[NoDelete] Changed name"),
             QStringLiteral("checked toggle is applied when Manual is clicked"));
}

void testDefaultOffLeavesNameUnchanged()
{
  bool toggleWasUnchecked = false;

  SimpleInstallDialog dialog(QStringLiteral("Plain Mod"));
  whenDialogOpen([&](SimpleInstallDialog* open) {
    auto* toggle =
        open->findChild<QCheckBox*>(QStringLiteral("nodeletePrefixToggle"));
    auto* ok = open->findChild<QPushButton*>(QStringLiteral("okBtn"));
    if (toggle == nullptr || ok == nullptr) {
      checkTrue(false, QStringLiteral("controls present in default-off test"));
      open->reject();
      return;
    }
    toggleWasUnchecked = !toggle->isChecked();
    ok->click();
  });

  const int rc = dialog.exec();
  checkEqual(QString::number(rc), QString::number(QDialog::Accepted),
             QStringLiteral("default-off dialog accepted"));
  checkTrue(toggleWasUnchecked, QStringLiteral("second dialog also starts unchecked"));
  checkEqual(dialog.getName(), QStringLiteral("Plain Mod"),
             QStringLiteral("default-off leaves the name unchanged"));
}

void testCancelPath()
{
  QString whileChecked;

  SimpleInstallDialog dialog(QStringLiteral("Cancel Me"));
  whenDialogOpen([&](SimpleInstallDialog* open) {
    auto* combo = open->findChild<QComboBox*>(QStringLiteral("nameCombo"));
    auto* toggle =
        open->findChild<QCheckBox*>(QStringLiteral("nodeletePrefixToggle"));
    auto* cancel = open->findChild<QPushButton*>(QStringLiteral("cancelBtn"));
    if (combo == nullptr || toggle == nullptr || cancel == nullptr) {
      checkTrue(false, QStringLiteral("controls present in cancel test"));
      open->reject();
      return;
    }
    toggle->setChecked(true);
    whileChecked = combo->currentText();
    cancel->click();
  });

  const int rc = dialog.exec();
  checkEqual(QString::number(rc), QString::number(QDialog::Rejected),
             QStringLiteral("Cancel rejects the quick dialog"));
  checkEqual(whileChecked, QStringLiteral("[NoDelete] Cancel Me"),
             QStringLiteral("toggle updates name before Cancel"));
  checkTrue(!dialog.manualRequested(), QStringLiteral("Cancel is not Manual"));
}

void testFomodToggleAndAccept()
{
  const QString preset = QStringLiteral("Fomod Example");
  QString beforeToggle;
  QString afterOn;
  QString afterOff;
  bool toggleWasVisible = false;
  bool toggleWasUnchecked = false;
  bool toggleBelowNameRow = false;

  FomodInstallerDialog dialog(preset);
  whenFomodDialogOpen([&](FomodInstallerDialog* open) {
    auto* combo = open->findChild<QComboBox*>(QStringLiteral("nameCombo"));
    auto* toggle =
        open->findChild<QCheckBox*>(QStringLiteral("nodeletePrefixToggle"));
    auto* next = open->findChild<QPushButton*>(QStringLiteral("nextBtn"));
    checkTrue(combo != nullptr, QStringLiteral("FOMOD nameCombo found"));
    checkTrue(toggle != nullptr, QStringLiteral("FOMOD toggle added to dialog"));
    checkTrue(next != nullptr, QStringLiteral("FOMOD nextBtn found"));
    if (combo == nullptr || toggle == nullptr || next == nullptr) {
      open->reject();
      return;
    }

    toggleWasVisible = toggle->isVisible();
    toggleWasUnchecked = !toggle->isChecked();
    toggleBelowNameRow =
        toggle->mapTo(open, QPoint(0, 0)).y() > combo->mapTo(open, QPoint(0, 0)).y() &&
        toggle->mapTo(open, QPoint(0, 0)).y() < next->mapTo(open, QPoint(0, 0)).y();
    beforeToggle = combo->currentText();

    toggle->setChecked(true);
    afterOn = combo->currentText();
    toggle->setChecked(false);
    afterOff = combo->currentText();

    toggle->setChecked(true);
    combo->setEditText(QStringLiteral("Fomod Edited"));
    next->click();
  });

  const int rc = dialog.exec();
  checkEqual(QString::number(rc), QString::number(QDialog::Accepted),
             QStringLiteral("FOMOD dialog accepted with Install button"));
  checkTrue(toggleWasVisible, QStringLiteral("FOMOD toggle is visible"));
  checkTrue(toggleWasUnchecked, QStringLiteral("FOMOD toggle starts unchecked"));
  checkTrue(toggleBelowNameRow,
            QStringLiteral("FOMOD toggle sits below the name row and above the buttons"));
  checkEqual(beforeToggle, preset, QStringLiteral("FOMOD name unchanged before toggle"));
  checkEqual(afterOn, QStringLiteral("[NoDelete] Fomod Example"),
             QStringLiteral("FOMOD toggle on adds [NoDelete] plus space"));
  checkEqual(afterOff, preset, QStringLiteral("FOMOD toggle off removes the prefix"));
  checkEqual(dialog.getName(), QStringLiteral("[NoDelete] Fomod Edited"),
             QStringLiteral("FOMOD checked toggle applies to edited name on Install"));
  checkTrue(!dialog.manualRequested(), QStringLiteral("FOMOD Install is not Manual"));
}

void testFomodManualPathHonorsToggle()
{
  FomodInstallerDialog dialog(QStringLiteral("Fomod Manual Example"));
  whenFomodDialogOpen([&](FomodInstallerDialog* open) {
    auto* combo = open->findChild<QComboBox*>(QStringLiteral("nameCombo"));
    auto* toggle =
        open->findChild<QCheckBox*>(QStringLiteral("nodeletePrefixToggle"));
    auto* manual = open->findChild<QPushButton*>(QStringLiteral("manualBtn"));
    if (combo == nullptr || toggle == nullptr || manual == nullptr) {
      checkTrue(false, QStringLiteral("FOMOD controls present in Manual-path test"));
      open->reject();
      return;
    }

    toggle->setChecked(true);
    combo->setEditText(QStringLiteral("Fomod Changed"));
    manual->click();
  });

  const int rc = dialog.exec();
  checkEqual(QString::number(rc), QString::number(QDialog::Rejected),
             QStringLiteral("FOMOD Manual button rejects the FOMOD dialog"));
  checkTrue(dialog.manualRequested(), QStringLiteral("FOMOD Manual path was requested"));
  checkEqual(dialog.getName(), QStringLiteral("[NoDelete] Fomod Changed"),
             QStringLiteral("FOMOD checked toggle is applied when Manual is clicked"));
}

void testFomodDefaultOffLeavesNameUnchanged()
{
  FomodInstallerDialog dialog(QStringLiteral("Fomod Plain"));
  whenFomodDialogOpen([&](FomodInstallerDialog* open) {
    auto* toggle =
        open->findChild<QCheckBox*>(QStringLiteral("nodeletePrefixToggle"));
    auto* next = open->findChild<QPushButton*>(QStringLiteral("nextBtn"));
    if (toggle == nullptr || next == nullptr) {
      checkTrue(false, QStringLiteral("FOMOD controls present in default-off test"));
      open->reject();
      return;
    }
    checkTrue(!toggle->isChecked(), QStringLiteral("fresh FOMOD dialog starts unchecked"));
    next->click();
  });

  const int rc = dialog.exec();
  checkEqual(QString::number(rc), QString::number(QDialog::Accepted),
             QStringLiteral("FOMOD default-off dialog accepted"));
  checkEqual(dialog.getName(), QStringLiteral("Fomod Plain"),
             QStringLiteral("FOMOD default-off leaves the name unchanged"));
}

void testManualToggleLayoutAndAccept()
{
  QString afterOn;
  QString afterOff;
  bool toggleWasUnchecked = false;
  bool toggleInGroupBox = false;
  bool toggleBetweenNameAndTree = false;

  InstallDialog dialog(QStringLiteral("Manual Example"));
  whenManualDialogOpen([&](InstallDialog* open) {
    auto* combo = open->findChild<QComboBox*>(QStringLiteral("nameCombo"));
    auto* toggle =
        open->findChild<QCheckBox*>(QStringLiteral("nodeletePrefixToggle"));
    auto* ok = open->findChild<QPushButton*>(QStringLiteral("okButton"));
    auto* group = open->findChild<QGroupBox*>(QStringLiteral("groupBox"));
    auto* tree = open->findChild<QWidget*>(QStringLiteral("treeContent"));
    checkTrue(combo != nullptr, QStringLiteral("Manual nameCombo found"));
    checkTrue(toggle != nullptr, QStringLiteral("Manual toggle added to dialog"));
    checkTrue(ok != nullptr, QStringLiteral("Manual okButton found"));
    checkTrue(group != nullptr, QStringLiteral("Manual groupBox found"));
    checkTrue(tree != nullptr, QStringLiteral("Manual treeContent found"));
    if (combo == nullptr || toggle == nullptr || ok == nullptr || group == nullptr ||
        tree == nullptr) {
      open->reject();
      return;
    }

    toggleWasUnchecked = !toggle->isChecked();
    toggleInGroupBox = toggle->parentWidget() == group;
    const int comboY = combo->mapTo(open, QPoint(0, 0)).y();
    const int toggleY = toggle->mapTo(open, QPoint(0, 0)).y();
    const int treeY = tree->mapTo(open, QPoint(0, 0)).y();
    toggleBetweenNameAndTree = toggleY > comboY && toggleY < treeY;

    toggle->setChecked(true);
    afterOn = combo->currentText();
    toggle->setChecked(false);
    afterOff = combo->currentText();

    toggle->setChecked(true);
    combo->setEditText(QStringLiteral("Manual Edited"));
    ok->click();
  });

  const int rc = dialog.exec();
  checkEqual(QString::number(rc), QString::number(QDialog::Accepted),
             QStringLiteral("Manual dialog accepted with OK button"));
  checkTrue(toggleWasUnchecked, QStringLiteral("Manual toggle starts unchecked"));
  checkTrue(toggleInGroupBox,
            QStringLiteral("Manual toggle is inserted in the group box with the name field"));
  checkTrue(toggleBetweenNameAndTree,
            QStringLiteral("Manual toggle sits below the name row and above the content tree"));
  checkEqual(afterOn, QStringLiteral("[NoDelete] Manual Example"),
             QStringLiteral("Manual toggle on adds [NoDelete] plus space"));
  checkEqual(afterOff, QStringLiteral("Manual Example"),
             QStringLiteral("Manual toggle off removes the prefix"));
  checkEqual(dialog.getName(), QStringLiteral("[NoDelete] Manual Edited"),
             QStringLiteral("Manual checked toggle applies to edited name on OK"));
}

void testManualDefaultOffLeavesNameUnchanged()
{
  InstallDialog dialog(QStringLiteral("Manual Plain"));
  whenManualDialogOpen([&](InstallDialog* open) {
    auto* toggle =
        open->findChild<QCheckBox*>(QStringLiteral("nodeletePrefixToggle"));
    auto* ok = open->findChild<QPushButton*>(QStringLiteral("okButton"));
    if (toggle == nullptr || ok == nullptr) {
      checkTrue(false, QStringLiteral("Manual controls present in default-off test"));
      open->reject();
      return;
    }
    checkTrue(!toggle->isChecked(),
              QStringLiteral("fresh Manual dialog starts unchecked"));
    ok->click();
  });

  const int rc = dialog.exec();
  checkEqual(QString::number(rc), QString::number(QDialog::Accepted),
             QStringLiteral("Manual default-off dialog accepted"));
  checkEqual(dialog.getName(), QStringLiteral("Manual Plain"),
             QStringLiteral("Manual default-off leaves the name unchanged"));
}

void testUnrelatedDialogIgnored()
{
  QDialog plainDialog;
  plainDialog.setWindowTitle(QStringLiteral("Not Quick Install"));
  plainDialog.show();
  QCoreApplication::processEvents();
  checkTrue(plainDialog.findChild<QCheckBox*>(QStringLiteral("nodeletePrefixToggle")) ==
                nullptr,
            QStringLiteral("unrelated QDialog gets no toggle"));
  plainDialog.close();
}

}  // namespace

int main(int argc, char** argv)
{
  QApplication app(argc, argv);

  if (argc < 2) {
    QTextStream(stderr) << "usage: nodelete_dialog_host <path-to-plugin.dll>\n";
    return 2;
  }

  QPluginLoader loader(QString::fromLocal8Bit(argv[1]));
  QObject* pluginObject = loader.instance();
  if (pluginObject == nullptr) {
    QTextStream(stderr) << "FAIL: QPluginLoader could not load plugin: "
                        << loader.errorString() << "\n";
    return 1;
  }

  auto* plugin = qobject_cast<MOBase::IPlugin*>(pluginObject);
  if (plugin == nullptr) {
    QTextStream(stderr) << "FAIL: loaded object does not implement MOBase::IPlugin\n";
    return 1;
  }

  checkEqual(plugin->name(), QStringLiteral("NoDelete Prefix"),
             QStringLiteral("plugin internal name"));
  checkTrue(plugin->description().contains(QStringLiteral("[NoDelete]")),
            QStringLiteral("plugin description mentions [NoDelete]"));
  checkTrue(plugin->init(nullptr), QStringLiteral("plugin init succeeds without organizer"));

  testToggleAddsPrefixAndAcceptedName();
  testToggleOffLeavesOriginalName();
  testExistingPrefixNotDuplicatedAndManualHonorsToggle();
  testDefaultOffLeavesNameUnchanged();
  testCancelPath();
  testFomodToggleAndAccept();
  testFomodManualPathHonorsToggle();
  testFomodDefaultOffLeavesNameUnchanged();
  testManualToggleLayoutAndAccept();
  testManualDefaultOffLeavesNameUnchanged();
  testUnrelatedDialogIgnored();

  QTextStream(stdout) << g_checks << " checks, " << g_failures << " failures\n";
  return g_failures == 0 ? 0 : 1;
}
