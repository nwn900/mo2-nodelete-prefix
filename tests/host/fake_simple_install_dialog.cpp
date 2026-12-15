#include "fake_simple_install_dialog.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

SimpleInstallDialog::SimpleInstallDialog(const QString& preset, QWidget* parent)
    : QDialog(parent)
{
  setWindowTitle(QStringLiteral("Quick Install"));

  auto* rootLayout = new QVBoxLayout(this);
  rootLayout->setObjectName(QStringLiteral("verticalLayout"));

  auto* nameRow = new QHBoxLayout();
  nameRow->setObjectName(QStringLiteral("horizontalLayout"));
  auto* nameLabel = new QLabel(QStringLiteral("Name"), this);
  nameLabel->setObjectName(QStringLiteral("label"));
  m_nameCombo = new QComboBox(this);
  m_nameCombo->setObjectName(QStringLiteral("nameCombo"));
  m_nameCombo->setEditable(true);
  m_nameCombo->addItem(preset);
  m_nameCombo->setCurrentIndex(0);
  m_nameCombo->lineEdit()->setClearButtonEnabled(false);
  nameRow->addWidget(nameLabel);
  nameRow->addWidget(m_nameCombo, 1);
  rootLayout->addLayout(nameRow);

  auto* buttonRow = new QHBoxLayout();
  buttonRow->setObjectName(QStringLiteral("horizontalLayout_2"));
  auto* manualButton = new QPushButton(QStringLiteral("Manual"), this);
  manualButton->setObjectName(QStringLiteral("manualBtn"));
  auto* okButton = new QPushButton(QStringLiteral("OK"), this);
  okButton->setObjectName(QStringLiteral("okBtn"));
  okButton->setDefault(true);
  auto* cancelButton = new QPushButton(QStringLiteral("Cancel"), this);
  cancelButton->setObjectName(QStringLiteral("cancelBtn"));
  buttonRow->addWidget(manualButton);
  buttonRow->addStretch(1);
  buttonRow->addWidget(okButton);
  buttonRow->addWidget(cancelButton);
  rootLayout->addLayout(buttonRow);

  connect(okButton, &QPushButton::clicked, this, &SimpleInstallDialog::onOkClicked);
  connect(cancelButton, &QPushButton::clicked, this,
          &SimpleInstallDialog::onCancelClicked);
  connect(manualButton, &QPushButton::clicked, this,
          &SimpleInstallDialog::onManualClicked);

  resize(400, 83);
}

QString SimpleInstallDialog::getName() const
{
  return m_nameCombo->currentText();
}

void SimpleInstallDialog::onOkClicked()
{
  accept();
}

void SimpleInstallDialog::onCancelClicked()
{
  reject();
}

void SimpleInstallDialog::onManualClicked()
{
  m_manual = true;
  reject();
}
