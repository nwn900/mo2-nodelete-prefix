#include "nodelete_prefix_plugin.h"

#include "modname_prefix.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QEvent>
#include <QLayout>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

// Control object names from the stock installer UI files. They have been
// unchanged across MO2 2.4.4, 2.5.0, and 2.5.2+:
//
//   SimpleInstallDialog  (installer_quick):  nameCombo, okBtn, cancelBtn, manualBtn
//   FomodInstallerDialog (installer_fomod):  nameCombo, nextBtn, prevBtn, cancelBtn, manualBtn
//   InstallDialog        (installer_manual): nameCombo, okButton, cancelButton, treeContent
constexpr auto kNameComboName = "nameCombo";
constexpr auto kQuickOkButtonName = "okBtn";
constexpr auto kFomodNextButtonName = "nextBtn";
constexpr auto kFomodPrevButtonName = "prevBtn";
constexpr auto kCancelBtnName = "cancelBtn";
constexpr auto kManualBtnName = "manualBtn";
constexpr auto kManualOkButtonName = "okButton";
constexpr auto kManualCancelButtonName = "cancelButton";
constexpr auto kManualTreeName = "treeContent";
constexpr auto kToggleObjectName = "nodeletePrefixToggle";

const QString& toggleLabel()
{
  static const QString label = QStringLiteral("Add [NoDelete] prefix");
  return label;
}

const QString& toggleToolTip()
{
  static const QString tip = QStringLiteral(
      "Adds \"[NoDelete] \" to the front of the mod name, including the space.");
  return tip;
}

struct InstallerDialogControls
{
  QComboBox* nameCombo = nullptr;
  QPushButton* acceptButton = nullptr;
  QPushButton* cancelButton = nullptr;
  QPushButton* manualButton = nullptr;
};

template <typename T>
T* findControl(QDialog* dialog, const char* objectName)
{
  return dialog->findChild<T*>(QLatin1String(objectName));
}

InstallerDialogControls findInstallerDialogControls(QDialog* dialog)
{
  if (dialog == nullptr) {
    return {};
  }

  auto* nameCombo = findControl<QComboBox>(dialog, kNameComboName);
  if (nameCombo == nullptr) {
    return {};
  }

  // Quick Install (installer_quick).
  if (auto* okButton = findControl<QPushButton>(dialog, kQuickOkButtonName)) {
    auto* cancelButton = findControl<QPushButton>(dialog, kCancelBtnName);
    auto* manualButton = findControl<QPushButton>(dialog, kManualBtnName);
    if (cancelButton != nullptr && manualButton != nullptr) {
      return {nameCombo, okButton, cancelButton, manualButton};
    }
  }

  // FOMOD Installer (installer_fomod).
  if (auto* nextButton = findControl<QPushButton>(dialog, kFomodNextButtonName)) {
    auto* prevButton = findControl<QPushButton>(dialog, kFomodPrevButtonName);
    auto* cancelButton = findControl<QPushButton>(dialog, kCancelBtnName);
    auto* manualButton = findControl<QPushButton>(dialog, kManualBtnName);
    if (prevButton != nullptr && cancelButton != nullptr && manualButton != nullptr) {
      return {nameCombo, nextButton, cancelButton, manualButton};
    }
  }

  // Manual Install (installer_manual).
  if (auto* okButton = findControl<QPushButton>(dialog, kManualOkButtonName)) {
    auto* cancelButton = findControl<QPushButton>(dialog, kManualCancelButtonName);
    auto* tree = findControl<QWidget>(dialog, kManualTreeName);
    if (cancelButton != nullptr && tree != nullptr) {
      return {nameCombo, okButton, cancelButton, nullptr};
    }
  }

  return {};
}

bool layoutItemContainsWidget(QLayoutItem* item, const QWidget* widget)
{
  if (item == nullptr) {
    return false;
  }
  if (item->widget() == widget) {
    return true;
  }
  if (QLayout* childLayout = item->layout()) {
    for (int index = 0; index < childLayout->count(); ++index) {
      if (layoutItemContainsWidget(childLayout->itemAt(index), widget)) {
        return true;
      }
    }
  }
  return false;
}

int rowContainingWidget(const QBoxLayout* layout, const QWidget* widget)
{
  if (layout == nullptr) {
    return -1;
  }
  for (int index = 0; index < layout->count(); ++index) {
    if (layoutItemContainsWidget(layout->itemAt(index), widget)) {
      return index;
    }
  }
  return -1;
}

// Inserts the toggle directly below the Name row. For Quick Install and FOMOD
// the name row lives in the dialog's root layout; for the Manual Install dialog
// it lives inside the dialog's group box, so use the combo box's parent layout.
void insertToggleAfterNameRow(QDialog* dialog, QComboBox* nameCombo,
                              QCheckBox* toggle)
{
  auto insertInto = [&](QBoxLayout* boxLayout) -> bool {
    const int nameRow = rowContainingWidget(boxLayout, nameCombo);
    if (nameRow < 0) {
      return false;
    }
    boxLayout->insertWidget(nameRow + 1, toggle);
    return true;
  };

  if (QWidget* nameHost = nameCombo->parentWidget()) {
    if (auto* hostLayout = qobject_cast<QBoxLayout*>(nameHost->layout())) {
      if (insertInto(hostLayout)) {
        return;
      }
    }
  }

  QLayout* rootLayout = dialog->layout();
  if (auto* rootBox = qobject_cast<QBoxLayout*>(rootLayout)) {
    if (!insertInto(rootBox)) {
      const int fallbackRow = rootBox->count() > 1 ? 1 : rootBox->count();
      rootBox->insertWidget(fallbackRow, toggle);
    }
    return;
  }
  if (rootLayout != nullptr) {
    rootLayout->addWidget(toggle);
    return;
  }

  auto* newLayout = new QVBoxLayout(dialog);
  newLayout->addWidget(toggle);
}

}  // namespace

NoDeletePrefixPlugin::NoDeletePrefixPlugin() = default;

NoDeletePrefixPlugin::~NoDeletePrefixPlugin()
{
  if (!m_filterInstalled) {
    return;
  }

  if (auto* application = QCoreApplication::instance()) {
    application->removeEventFilter(this);
  }
  m_filterInstalled = false;
}

bool NoDeletePrefixPlugin::init(MOBase::IOrganizer* organizer)
{
  // The plugin only needs Qt widget access. It deliberately does not call any
  // IOrganizer virtual method, which keeps it compatible across MO2 2.5.x
  // uibase revisions whose IOrganizer vtables differ.
  Q_UNUSED(organizer);

  if (m_filterInstalled) {
    return true;
  }

  auto* application = QCoreApplication::instance();
  if (application == nullptr) {
    qWarning("NoDelete Prefix: cannot install the dialog watcher before QApplication exists");
    return false;
  }

  application->installEventFilter(this);
  m_filterInstalled = true;
  return true;
}

QString NoDeletePrefixPlugin::name() const
{
  return QStringLiteral("NoDelete Prefix");
}

QString NoDeletePrefixPlugin::author() const
{
  return QStringLiteral("NoDelete Prefix contributors");
}

QString NoDeletePrefixPlugin::description() const
{
  return QStringLiteral(
      "Adds an \"Add [NoDelete] prefix\" toggle to MO2's Quick Install, "
      "FOMOD Installer, and Manual Install dialogs. When enabled, the mod "
      "name is prefixed with \"[NoDelete] \".");
}

MOBase::VersionInfo NoDeletePrefixPlugin::version() const
{
  return MOBase::VersionInfo(1, 1, 0);
}

QList<MOBase::PluginSetting> NoDeletePrefixPlugin::settings() const
{
  return {};
}

bool NoDeletePrefixPlugin::eventFilter(QObject* watched, QEvent* event)
{
  if (event->type() == QEvent::Show) {
    if (auto* dialog = qobject_cast<QDialog*>(watched)) {
      if (isInstallerDialog(dialog)) {
        attachToggle(dialog);
      }
    }
  }
  return QObject::eventFilter(watched, event);
}

bool NoDeletePrefixPlugin::isInstallerDialog(QDialog* dialog)
{
  const InstallerDialogControls controls = findInstallerDialogControls(dialog);
  return controls.nameCombo != nullptr && controls.acceptButton != nullptr &&
         controls.cancelButton != nullptr;
}

void NoDeletePrefixPlugin::attachToggle(QDialog* dialog)
{
  if (dialog->findChild<QCheckBox*>(QLatin1String(kToggleObjectName)) != nullptr) {
    return;
  }

  const InstallerDialogControls controls = findInstallerDialogControls(dialog);
  if (controls.nameCombo == nullptr) {
    return;
  }

  const QSize originalSize = dialog->size();

  auto* toggle = new QCheckBox(toggleLabel(), dialog);
  toggle->setObjectName(QLatin1String(kToggleObjectName));
  toggle->setToolTip(toggleToolTip());
  toggle->setChecked(false);
  insertToggleAfterNameRow(dialog, controls.nameCombo, toggle);
  toggle->show();

  // Keep keyboard focus in visual order: name field, toggle, then buttons.
  QWidget::setTabOrder(controls.nameCombo, toggle);
  if (controls.manualButton != nullptr) {
    QWidget::setTabOrder(toggle, controls.manualButton);
  } else if (controls.acceptButton != nullptr) {
    QWidget::setTabOrder(toggle, controls.acceptButton);
  }

  // Update the name as the user flips the toggle. The receiver context is the
  // combo box, so Qt disconnects these lambdas automatically when the dialog
  // (and its children) are destroyed.
  auto* nameCombo = controls.nameCombo;
  QObject::connect(toggle, &QCheckBox::toggled, nameCombo,
                   [nameCombo](bool enabled) {
                     applyToggleState(nameCombo, enabled);
                   });

  // If the user edited the name after enabling the toggle, still make sure the
  // checked toggle is honored when the dialog is accepted (OK or Install).
  QObject::connect(dialog, &QDialog::accepted, nameCombo, [nameCombo, toggle]() {
    if (toggle->isChecked()) {
      nameCombo->setEditText(nodelete::addNoDeletePrefix(nameCombo->currentText()));
    }
  });

  // "Manual" in the Quick Install and FOMOD dialogs hands dialog.getName() back
  // to the installer and then opens the Manual Install dialog, so honor the
  // checked toggle on that path too.
  if (controls.manualButton != nullptr) {
    QObject::connect(controls.manualButton, &QPushButton::clicked, nameCombo,
                     [nameCombo, toggle]() {
                       if (toggle->isChecked()) {
                         nameCombo->setEditText(
                             nodelete::addNoDeletePrefix(nameCombo->currentText()));
                       }
                     });
  }

  // Let the layout grow to fit the new row before the Show event finishes, but
  // never shrink the dialog below the size it was about to open at.
  if (QWidget* nameHost = nameCombo->parentWidget()) {
    if (QLayout* hostLayout = nameHost->layout()) {
      hostLayout->activate();
    }
  }
  if (QLayout* rootLayout = dialog->layout()) {
    rootLayout->activate();
  }
  dialog->adjustSize();
  dialog->resize(dialog->size().expandedTo(originalSize));
}

void NoDeletePrefixPlugin::applyToggleState(QComboBox* nameCombo, bool enabled)
{
  if (nameCombo == nullptr) {
    return;
  }

  const QString currentName = nameCombo->currentText();
  nameCombo->setEditText(enabled ? nodelete::addNoDeletePrefix(currentName)
                                 : nodelete::removeNoDeletePrefix(currentName));
}
