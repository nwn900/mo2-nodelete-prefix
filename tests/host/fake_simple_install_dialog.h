#ifndef NODELETE_TEST_FAKE_SIMPLE_INSTALL_DIALOG_H
#define NODELETE_TEST_FAKE_SIMPLE_INSTALL_DIALOG_H

#include <QDialog>
#include <QString>

class QComboBox;

// Test double for installer_quick's SimpleInstallDialog. It intentionally has
// the same class name, window title, layout shape, and child object names as
// the real dialog so the plugin's production detection and wiring are tested.
class SimpleInstallDialog : public QDialog
{
  Q_OBJECT

public:
  explicit SimpleInstallDialog(const QString& preset, QWidget* parent = nullptr);

  bool manualRequested() const { return m_manual; }
  QString getName() const;

private slots:
  void onOkClicked();
  void onCancelClicked();
  void onManualClicked();

private:
  QComboBox* m_nameCombo = nullptr;
  bool m_manual = false;
};

#endif  // NODELETE_TEST_FAKE_SIMPLE_INSTALL_DIALOG_H
