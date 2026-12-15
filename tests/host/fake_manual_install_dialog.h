#ifndef NODELETE_TEST_FAKE_MANUAL_INSTALL_DIALOG_H
#define NODELETE_TEST_FAKE_MANUAL_INSTALL_DIALOG_H

#include <QDialog>
#include <QString>

class QComboBox;

// Test double for installer_manual's InstallDialog. Matches the stock class
// name, window title, group-box layout, and control object names.
class InstallDialog : public QDialog
{
  Q_OBJECT

public:
  explicit InstallDialog(const QString& preset, QWidget* parent = nullptr);

  QString getName() const;

private slots:
  void onOkClicked();
  void onCancelClicked();

private:
  QComboBox* m_nameCombo = nullptr;
};

#endif  // NODELETE_TEST_FAKE_MANUAL_INSTALL_DIALOG_H
