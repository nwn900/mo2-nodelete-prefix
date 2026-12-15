#include "fake_fomod_installer_dialog.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

FomodInstallerDialog::FomodInstallerDialog(const QString& preset, QWidget* parent)
    : QDialog(parent)
{
  setWindowTitle(QStringLiteral("FOMOD Installer"));

  auto* rootLayout = new QVBoxLayout(this);
  rootLayout->setObjectName(QStringLiteral("verticalLayout"));

  auto* nameRow = new QHBoxLayout();
  nameRow->setObjectName(QStringLiteral("horizontalLayout_2"));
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

  auto* formLayout = new QFormLayout();
  formLayout->setObjectName(QStringLiteral("formLayout"));
  formLayout->addRow(QStringLiteral("Author"),
                     new QLabel(QStringLiteral("Test Author"), this));
  formLayout->addRow(QStringLiteral("Version"),
                     new QLabel(QStringLiteral("1.0"), this));
  rootLayout->addLayout(formLayout);

  auto* description = new QLabel(QStringLiteral("FOMOD test content"), this);
  description->setObjectName(QStringLiteral("descriptionText"));
  description->setMinimumHeight(160);
  rootLayout->addWidget(description);

  auto* buttonRow = new QHBoxLayout();
  buttonRow->setObjectName(QStringLiteral("horizontalLayout_3"));
  auto* manualButton = new QPushButton(QStringLiteral("Manual"), this);
  manualButton->setObjectName(QStringLiteral("manualBtn"));
  auto* prevButton = new QPushButton(QStringLiteral("Back"), this);
  prevButton->setObjectName(QStringLiteral("prevBtn"));
  prevButton->setEnabled(false);
  auto* nextButton = new QPushButton(QStringLiteral("Install"), this);
  nextButton->setObjectName(QStringLiteral("nextBtn"));
  nextButton->setDefault(true);
  auto* cancelButton = new QPushButton(QStringLiteral("Cancel"), this);
  cancelButton->setObjectName(QStringLiteral("cancelBtn"));
  buttonRow->addWidget(manualButton);
  buttonRow->addStretch(1);
  buttonRow->addWidget(prevButton);
  buttonRow->addWidget(nextButton);
  buttonRow->addWidget(cancelButton);
  rootLayout->addLayout(buttonRow);

  connect(nextButton, &QPushButton::clicked, this,
          &FomodInstallerDialog::onNextClicked);
  connect(cancelButton, &QPushButton::clicked, this,
          &FomodInstallerDialog::onCancelClicked);
  connect(manualButton, &QPushButton::clicked, this,
          &FomodInstallerDialog::onManualClicked);

  resize(769, 477);
}

QString FomodInstallerDialog::getName() const
{
  return m_nameCombo->currentText();
}

void FomodInstallerDialog::onNextClicked()
{
  accept();
}

void FomodInstallerDialog::onCancelClicked()
{
  reject();
}

void FomodInstallerDialog::onManualClicked()
{
  m_manual = true;
  reject();
}
