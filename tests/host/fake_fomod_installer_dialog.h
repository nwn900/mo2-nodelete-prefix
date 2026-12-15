#ifndef NODELETE_TEST_FAKE_FOMOD_INSTALLER_DIALOG_H
#define NODELETE_TEST_FAKE_FOMOD_INSTALLER_DIALOG_H

#include <QDialog>
#include <QString>

class QComboBox;

// Test double for installer_fomod's FomodInstallerDialog. Matches the stock
// class name, window title, layout shape, and control object names.
class FomodInstallerDialog : public QDialog
{
  Q_OBJECT

public:
  explicit FomodInstallerDialog(const QString& preset, QWidget* parent = nullptr);

  bool manualRequested() const { return m_manual; }
  QString getName() const;

private slots:
  void onNextClicked();
  void onCancelClicked();
  void onManualClicked();

private:
  QComboBox* m_nameCombo = nullptr;
  bool m_manual = false;
};

#endif  // NODELETE_TEST_FAKE_FOMOD_INSTALLER_DIALOG_H
