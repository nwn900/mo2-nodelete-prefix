#ifndef NODELETE_PREFIX_PLUGIN_H
#define NODELETE_PREFIX_PLUGIN_H

#include "iplugin.h"

#include <QObject>

class QComboBox;
class QDialog;

// Adds an "Add [NoDelete] prefix" checkbox to MO2's mod-name installer dialogs:
//   - Quick Install  (installer_quick's SimpleInstallDialog)
//   - FOMOD          (installer_fomod's FomodInstallerDialog)
//   - Manual Install (installer_manual's InstallDialog)
// The plugin watches for the dialogs to appear and only relies on their stable
// control object names, so it works on stock MO2 without patching any installer
// plugin or MO2 itself.
class NoDeletePrefixPlugin : public QObject, public MOBase::IPlugin
{
  Q_OBJECT
  Q_PLUGIN_METADATA(IID "org.modorganizer.NoDeletePrefixPlugin")
  Q_INTERFACES(MOBase::IPlugin)

public:
  NoDeletePrefixPlugin();
  ~NoDeletePrefixPlugin() override;

  bool init(MOBase::IOrganizer* organizer) override;
  QString name() const override;
  QString author() const override;
  QString description() const override;
  MOBase::VersionInfo version() const override;
  QList<MOBase::PluginSetting> settings() const override;

protected:
  bool eventFilter(QObject* watched, QEvent* event) override;

private:
  static bool isInstallerDialog(QDialog* dialog);
  static void attachToggle(QDialog* dialog);
  static void applyToggleState(QComboBox* nameCombo, bool enabled);

  bool m_filterInstalled = false;
};

#endif  // NODELETE_PREFIX_PLUGIN_H
