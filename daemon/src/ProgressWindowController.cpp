#include "ProgressWindowController.h"

#include <algorithm>

#include <QDialog>
#include <QLabel>
#include <QProgressBar>
#include <QTimer>
#include <QVBoxLayout>

ProgressWindowController::ProgressWindowController(QObject* parent)
    : QObject(parent)
{
}

void ProgressWindowController::uploadStarted(const QString& fileName)
{
    ensureWindow();
    updateFileName(fileName);
    updateProgress(0);

    if (m_statusLabel) {
        m_statusLabel->setText("Receiving file");
    }

    if (m_dialog) {
        m_dialog->show();
        m_dialog->raise();
        m_dialog->activateWindow();
    }
}

void ProgressWindowController::uploadProgress(const QString& fileName, int percent)
{
    ensureWindow();
    updateFileName(fileName);
    updateProgress(percent);

    if (m_statusLabel) {
        m_statusLabel->setText("Receiving file");
    }
}

void ProgressWindowController::uploadFinished(const QString& fileName)
{
    if (!m_dialog) {
        return;
    }

    updateFileName(fileName);
    updateProgress(100);

    if (m_statusLabel) {
        m_statusLabel->setText("File received");
    }

    QTimer::singleShot(700, this, [this] {
        resetWindow();
    });
}

void ProgressWindowController::uploadFailed(const QString& fileName, const QString& reason)
{
    ensureWindow();
    updateFileName(fileName);

    if (m_statusLabel) {
        m_statusLabel->setText(reason.isEmpty() ? "Upload failed" : reason);
    }

    if (m_progressBar) {
        m_progressBar->setRange(0, 100);
        m_progressBar->setValue(0);
    }

    if (m_dialog) {
        m_dialog->show();
        m_dialog->raise();
        m_dialog->activateWindow();
    }

    QTimer::singleShot(2500, this, [this] {
        resetWindow();
    });
}

void ProgressWindowController::ensureWindow()
{
    if (m_dialog) {
        return;
    }

    auto* dialog = new QDialog;
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle("Gnome Drop");
    dialog->setModal(false);
    dialog->resize(360, 120);
    dialog->setStyleSheet(R"(
        QDialog {
            background-color: #ffffff;
        }

        QLabel#statusLabel {
            color: #1e1e1e;
            font-size: 15px;
            font-weight: 600;
        }

        QLabel#fileNameLabel {
            color: #5f6368;
            font-size: 13px;
        }

        QProgressBar {
            min-height: 10px;
            max-height: 10px;
            border: none;
            border-radius: 5px;
            background-color: #e8eaed;
            text-align: center;
            color: transparent;
        }

        QProgressBar::chunk {
            border-radius: 5px;
            background-color: #3584e4;
        }
    )");

    auto* layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(20, 18, 20, 20);
    layout->setSpacing(12);

    auto* statusLabel = new QLabel(dialog);
    auto* fileNameLabel = new QLabel(dialog);
    auto* progressBar = new QProgressBar(dialog);

    statusLabel->setObjectName("statusLabel");
    fileNameLabel->setObjectName("fileNameLabel");

    fileNameLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    fileNameLabel->setWordWrap(true);

    progressBar->setRange(0, 100);
    progressBar->setValue(0);
    progressBar->setTextVisible(false);

    layout->addWidget(statusLabel);
    layout->addWidget(fileNameLabel);
    layout->addWidget(progressBar);

    connect(dialog, &QObject::destroyed, this, [this] {
        m_dialog = nullptr;
        m_fileNameLabel = nullptr;
        m_statusLabel = nullptr;
        m_progressBar = nullptr;
    });

    m_dialog = dialog;
    m_fileNameLabel = fileNameLabel;
    m_statusLabel = statusLabel;
    m_progressBar = progressBar;
}

void ProgressWindowController::resetWindow()
{
    if (!m_dialog) {
        return;
    }

    m_dialog->close();
}

void ProgressWindowController::updateFileName(const QString& fileName)
{
    if (m_fileNameLabel) {
        m_fileNameLabel->setText(fileName);
    }
}

void ProgressWindowController::updateProgress(int percent)
{
    if (!m_progressBar) {
        return;
    }

    percent = std::clamp(percent, 0, 100);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(percent);
}
