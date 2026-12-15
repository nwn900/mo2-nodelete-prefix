#include "fake_manual_install_dialog.h"

#include <QComboBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

InstallDialog::InstallDialog(const QString& preset, QWidget* parent) : QDialog(parent)
{
  setWindowTitle(QStringLiteral("Install Mods"));

  auto* rootLayout = new QVBoxLayout(this);
  rootLayout->setObjectName(QStringLiteral("verticalLayout"));

  auto* groupBox = new QGroupBox(this);
  groupBox->setObjectName(QStringLiteral("groupBox"));
  auto* groupLayout = new QVBoxLayout(groupBox);
  groupLayout->setObjectName(QStringLiteral("verticalLayout_3"));

  auto* nameRow = new QHBoxLayout();
  nameRow->setObjectName(QStringLiteral("horizontalLayout_3"));
  auto* nameLabel = new QLabel(QStringLiteral("Name"), groupBox);
  nameLabel->setObjectName(QStringLiteral("label"));
  m_nameCombo = new QComboBox(groupBox);
  m_nameCombo->setObjectName(QStringLiteral("nameCombo"));
  m_nameCombo->setEditable(true);
  m_nameCombo->addItem(preset);
  m_nameCombo->setCurrentIndex(0);
  m_nameCombo->lineEdit()->setClearButtonEnabled(false);
  nameRow->addWidget(nameLabel);
  nameRow->addWidget(m_nameCombo, 1);
  groupLayout->addLayout(nameRow);

  auto* contentLabel = new QLabel(QStringLiteral("Content"), groupBox);
  contentLabel->setObjectName(QStringLiteral("label_3"));
  groupLayout->addWidget(contentLabel);

  auto* tree = new QTreeWidget(groupBox);
  tree->setObjectName(QStringLiteral("treeContent"));
  tree->setHeaderHidden(true);
  tree->setMinimumHeight(220);
  new QTreeWidgetItem(tree, QStringList{QStringLiteral("<data>")});
  groupLayout->addWidget(tree, 1);
  rootLayout->addWidget(groupBox, 1);

  auto* bottomRow = new QHBoxLayout();
  bottomRow->setObjectName(QStringLiteral("horizontalLayout_2"));
  auto* problemLabel = new QLabel(QStringLiteral("The content looks valid."), this);
  problemLabel->setObjectName(QStringLiteral("problemLabel"));
  auto* okButton = new QPushButton(QStringLiteral("OK"), this);
  okButton->setObjectName(QStringLiteral("okButton"));
  okButton->setDefault(true);
  auto* cancelButton = new QPushButton(QStringLiteral("Cancel"), this);
  cancelButton->setObjectName(QStringLiteral("cancelButton"));
  bottomRow->addWidget(problemLabel);
  bottomRow->addStretch(1);
  bottomRow->addWidget(okButton);
  bottomRow->addWidget(cancelButton);
  rootLayout->addLayout(bottomRow);

  connect(okButton, &QPushButton::clicked, this, &InstallDialog::onOkClicked);
  connect(cancelButton, &QPushButton::clicked, this,
          &InstallDialog::onCancelClicked);

  resize(516, 407);
}

QString InstallDialog::getName() const
{
  return m_nameCombo->currentText();
}

void InstallDialog::onOkClicked()
{
  accept();
}

void InstallDialog::onCancelClicked()
{
  reject();
}
