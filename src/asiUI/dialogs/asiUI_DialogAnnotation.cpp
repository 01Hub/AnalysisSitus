//-----------------------------------------------------------------------------
// Created on: 17 March 2026
//-----------------------------------------------------------------------------
// Copyright (c) 2017, Sergey Slyadnev
// All rights reserved.
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are met:
//
//    * Redistributions of source code must retain the above copyright
//      notice, this list of conditions and the following disclaimer.
//    * Redistributions in binary form must reproduce the above copyright
//      notice, this list of conditions and the following disclaimer in the
//      documentation and/or other materials provided with the distribution.
//    * Neither the name of the copyright holder(s) nor the
//      names of all contributors may be used to endorse or promote products
//      derived from this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
// ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
// WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
// DISCLAIMED. IN NO EVENT SHALL THE AUTHORS OR CONTRIBUTORS BE LIABLE FOR ANY
// DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
// (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
// LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
// ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
// SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
//-----------------------------------------------------------------------------

// Own include
#include <asiUI_DialogAnnotation.h>

// Qt includes
#pragma warning(push, 0)
#include <QColorDialog>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QVBoxLayout>
#pragma warning(pop)

//-----------------------------------------------------------------------------

static void UpdateColorButton(QPushButton* btn, const QColor& c)
{
  btn->setStyleSheet(
    QString("QPushButton { background-color: %1; border: 1px solid #555; "
            "border-radius: 3px; min-width: 40px; min-height: 20px; }"
            "QPushButton:hover { border: 1px solid #888; }")
    .arg(c.name())
  );
}

//-----------------------------------------------------------------------------

asiUI_DialogAnnotation::asiUI_DialogAnnotation(QWidget* parent)
: QDialog(parent),
  m_color(255, 80, 25)
{
  // Editors.
  m_pTextEdit = new QLineEdit();
  m_pTextEdit->setText("Annotation");
  m_pTextEdit->setMinimumWidth(200);

  m_pColorBtn = new QPushButton();
  UpdateColorButton(m_pColorBtn, m_color);

  m_pSizeSpin = new QSpinBox();
  m_pSizeSpin->setRange(6, 72);
  m_pSizeSpin->setValue(16);

  // Buttons.
  QPushButton* pOk     = new QPushButton("OK");
  QPushButton* pCancel = new QPushButton("Cancel");
  //
  connect(m_pColorBtn, SIGNAL(clicked()), this, SLOT(onPickColor()));
  connect(pOk,         SIGNAL(clicked()), this, SLOT(onOk()));
  connect(pCancel,     SIGNAL(clicked()), this, SLOT(reject()));

  // Group box.
  QGroupBox*   pGroup = new QGroupBox("Annotation");
  QGridLayout* pGrid  = new QGridLayout(pGroup);
  pGrid->setSpacing(5);
  //
  pGrid->addWidget(new QLabel("Text:"),  0, 0);
  pGrid->addWidget(m_pTextEdit,          0, 1);
  pGrid->addWidget(new QLabel("Color:"), 1, 0);
  pGrid->addWidget(m_pColorBtn,          1, 1);
  pGrid->addWidget(new QLabel("Size:"),  2, 0);
  pGrid->addWidget(m_pSizeSpin,          2, 1);
  //
  pGrid->setColumnStretch(0, 0);
  pGrid->setColumnStretch(1, 1);

  // Button row.
  QHBoxLayout* pBtnLayout = new QHBoxLayout();
  pBtnLayout->addStretch();
  pBtnLayout->addWidget(pOk);
  pBtnLayout->addWidget(pCancel);

  // Main layout.
  QVBoxLayout* pMainLayout = new QVBoxLayout();
  pMainLayout->addWidget(pGroup);
  pMainLayout->addLayout(pBtnLayout);
  pMainLayout->setContentsMargins(10, 10, 10, 10);

  this->setLayout(pMainLayout);
  this->setWindowModality(Qt::WindowModal);
  this->setWindowTitle("Add Annotation");

  m_pTextEdit->setFocus();
  m_pTextEdit->selectAll();
}

//-----------------------------------------------------------------------------

asiUI_DialogAnnotation::~asiUI_DialogAnnotation()
{}

//-----------------------------------------------------------------------------

QString asiUI_DialogAnnotation::GetText() const
{
  return m_pTextEdit->text();
}

//-----------------------------------------------------------------------------

QColor asiUI_DialogAnnotation::GetColor() const
{
  return m_color;
}

//-----------------------------------------------------------------------------

int asiUI_DialogAnnotation::GetFontSize() const
{
  return m_pSizeSpin->value();
}

//-----------------------------------------------------------------------------

void asiUI_DialogAnnotation::onOk()
{
  if ( !m_pTextEdit->text().isEmpty() )
    this->accept();
}

//-----------------------------------------------------------------------------

void asiUI_DialogAnnotation::onPickColor()
{
  QColor c = QColorDialog::getColor(m_color, this, "Pick text color");
  //
  if ( c.isValid() )
  {
    m_color = c;
    UpdateColorButton(m_pColorBtn, m_color);
  }
}
