#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "../Verification/SHA256.h"

#include <QApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QPushButton>
#include <QUrl>
#include <QDateTime>
#include <QElapsedTimer>
#include <QIcon>
#include <QPixmap>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    this->setStyleSheet(
        "QMainWindow {"
        "background-color: #F5F7FA;"
        "}"
        );

    ui->lblPercent->setStyleSheet(
        "font-size:48px;"
        "font-weight:700;"
        "color:#0F172A;");

    ui->lblTransferState->setStyleSheet(
        "font-size:16px;"
        "font-weight:600;"
        "color:#2563EB;");


    ui->lblVersion->setStyleSheet(
        "color:#64748B;"
        "font-size:10pt;");

    setWindowIcon(QIcon(":/resources/FileFlock.ico"));

    ui->lblLogo->setPixmap(
        QPixmap(":/resources/FileFlock.png")
            .scaled(40,
                    40,
                    Qt::KeepAspectRatio,
                    Qt::SmoothTransformation));

    QString buttonStyle =
        "QPushButton {"
        "background-color: #F8FAFC;"
        "border: 1px solid #CBD5E1;"
        "border-radius: 8px;"
        "padding: 8px 14px;"
        "font-weight: 600;"
        "color: #0F172A;"
        "}"
        "QPushButton:hover {"
        "background-color: #E0F2FE;"
        "border: 1px solid #38BDF8;"
        "}"
        "QPushButton:pressed {"
        "background-color: #BAE6FD;"
        "}";

    ui->btnSource->setStyleSheet(buttonStyle);
    ui->btnDestination->setStyleSheet(buttonStyle);
    ui->btnTransfer->setStyleSheet(buttonStyle);
    ui->btnPause->setStyleSheet(buttonStyle);
    ui->btnCancel->setStyleSheet(buttonStyle);
    ui->btnOpenDestination->setStyleSheet(buttonStyle);
    ui->btnOpenQueue->setStyleSheet(buttonStyle);

    QString progressStyle =
        "QProgressBar {"
        "border: 1px solid #CBD5E1;"
        "border-radius: 6px;"
        "background-color: #E5E7EB;"
        "height: 12px;"
        "text-align: center;"
        "}"
        "QProgressBar::chunk {"
        "background-color: #2563EB;"
        "border-radius: 6px;"
        "}";

    ui->progressBar->setStyleSheet(progressStyle);

    connect(ui->btnSource, &QPushButton::clicked,
            this, &MainWindow::browseSource);

    connect(ui->btnDestination, &QPushButton::clicked,
            this, &MainWindow::browseDestination);

    connect(ui->btnTransfer, &QPushButton::clicked,
            this, &MainWindow::startTransfer);

    connect(ui->btnPause, &QPushButton::clicked,
            this, &MainWindow::pauseTransfer);

    connect(ui->btnCancel, &QPushButton::clicked,
            this, &MainWindow::cancelTransfer);

    connect(ui->btnOpenDestination, &QPushButton::clicked,
            this, &MainWindow::openDestination);

    connect(ui->btnOpenQueue, &QPushButton::clicked,
            this, &MainWindow::openQueue);

    ui->progressBar->setValue(0);
    ui->lblPercent->setText("0%");
    ui->lblTransferState->setText("Ready");
}

void MainWindow::browseSource()
{
    QString filePath = QFileDialog::getOpenFileName(
        this,
        "Select Source File");

    if (filePath.isEmpty())
    {
        return;
    }

    sourcePath = filePath;

    QFileInfo info(sourcePath);

    ui->lblFileName->setText(info.fileName());
    ui->lblSourcePath->setText(sourcePath);
    ui->lblFileSize->setText(
        QString::number(info.size() / (1024.0 * 1024.0), 'f', 2) + " MB");

    ui->lblFileType->setText(info.suffix().isEmpty()
                                 ? "Unknown"
                                 : info.suffix().toUpper() + " File");

    ui->lblTransferState->setText("Source selected");
}

void MainWindow::browseDestination()
{
    QString folderPath = QFileDialog::getExistingDirectory(
        this,
        "Select Destination Folder");

    if (folderPath.isEmpty())
    {
        return;
    }

    destinationPath = folderPath;

    ui->lblDestinationPath->setText(destinationPath);
    ui->lblTransferState->setText("Destination selected");
}

void MainWindow::startTransfer()
{
    if (sourcePath.isEmpty())
    {
        QMessageBox::warning(this,
                             "Missing Source",
                             "Please select a source file first.");
        return;
    }

    if (destinationPath.isEmpty())
    {
        QMessageBox::warning(this,
                             "Missing Destination",
                             "Please select a destination folder first.");
        return;
    }

    QFileInfo sourceInfo(sourcePath);

    QString finalDestination =
        QDir(destinationPath).filePath(sourceInfo.fileName());

    QFile sourceFile(sourcePath);
    QFile destinationFile(finalDestination);

    if (!sourceFile.open(QIODevice::ReadOnly))
    {
        QMessageBox::warning(this,
                             "FileFlock",
                             "Could not open source file.");
        return;
    }

    if (!destinationFile.open(QIODevice::WriteOnly))
    {
        QMessageBox::warning(this,
                             "FileFlock",
                             "Could not create destination file.");
        return;
    }

    qint64 totalSize = sourceFile.size();
    qint64 copied = 0;
    const qint64 bufferSize = 1024 * 1024;

    QElapsedTimer timer;
    timer.start();

    QString totalSizeText =
        QString::number(totalSize / (1024.0 * 1024.0), 'f', 2) + " MB";

    ui->progressBar->setValue(0);
    ui->lblPercent->setText("0%");
    ui->lblTransferState->setText("Transfer in Progress...");
    ui->lblVerificationStatus->setText("PENDING");
    ui->lblVerificationStatus->setStyleSheet(
        "color:#F59E0B;"
        "font-weight:700;");
    ui->lblVerificationDescription->setText(
        "File will be verified after transfer completes.");

    ui->lblCopiedValue->setText("0 MB / " + totalSizeText);
    ui->lblSpeedValue->setText("0 MB/s");
    ui->lblTimeValue->setText("-- sec");
    ui->lblFileCount->setText("1 File");

    ui->lblStartTimeValue->setText(
        QDateTime::currentDateTime().toString("dd MMM yyyy hh:mm AP"));

    QApplication::processEvents();

    while (!sourceFile.atEnd())
    {
        QByteArray buffer = sourceFile.read(bufferSize);

        if (buffer.isEmpty())
        {
            break;
        }

        qint64 written = destinationFile.write(buffer);

        if (written != buffer.size())
        {
            sourceFile.close();
            destinationFile.close();

            ui->lblTransferState->setText("Transfer incomplete");

            QMessageBox::warning(this,
                                 "FileFlock",
                                 "Write failed.");
            return;
        }

        copied += written;

        int progress =
            totalSize > 0
                ? static_cast<int>((copied * 100) / totalSize)
                : 0;

        double copiedMB = copied / (1024.0 * 1024.0);
        double totalMB = totalSize / (1024.0 * 1024.0);

        double elapsedSeconds = timer.elapsed() / 1000.0;
        double speedMBps =
            elapsedSeconds > 0
                ? copiedMB / elapsedSeconds
                : 0;

        double remainingMB = totalMB - copiedMB;
        double etaSeconds =
            speedMBps > 0
                ? remainingMB / speedMBps
                : 0;

        ui->progressBar->setValue(progress);
        ui->lblPercent->setText(QString::number(progress) + "%");

        ui->lblCopiedValue->setText(
            QString::number(copiedMB, 'f', 2) +
            " MB / " +
            QString::number(totalMB, 'f', 2) +
            " MB");

        ui->lblSpeedValue->setText(
            QString::number(speedMBps, 'f', 2) + " MB/s");

        ui->lblTimeValue->setText(
            etaSeconds > 1
                ? QString::number(static_cast<int>(etaSeconds)) + " sec"
                : "< 1 sec");

        QApplication::processEvents();
    }

    sourceFile.close();
    destinationFile.close();

    if (copied == totalSize)
    {
        ui->progressBar->setValue(100);
        ui->lblPercent->setText("100%");
        ui->lblCopiedValue->setText(
            totalSizeText + " / " + totalSizeText);
        ui->lblTimeValue->setText("0 sec");

        ui->lblTransferState->setText("Verifying...");
        ui->lblVerificationStatus->setText("VERIFYING...");
        ui->lblVerificationStatus->setStyleSheet(
            "color:#2563EB;"
            "font-weight:700;");
        ui->lblVerificationDescription->setText(
            "Calculating SHA-256 checksum...");

        QApplication::processEvents();

        std::string sourceHash =
            sha256File(sourcePath.toStdString());

        std::string destinationHash =
            sha256File(finalDestination.toStdString());

        if (!sourceHash.empty() &&
            !destinationHash.empty() &&
            sourceHash == destinationHash)
        {
            ui->lblTransferState->setText("Verified Transfer Complete");
            ui->lblVerificationStatus->setText("VERIFIED");
            ui->lblVerificationStatus->setStyleSheet(
                "color:#16A34A;"
                "font-weight:700;");
            ui->lblVerificationDescription->setText(
                "Source and destination files are identical.");

            QMessageBox::information(this,
                                     "FileFlock",
                                     "Transfer completed and verified successfully.");
        }
        else
        {
            ui->lblTransferState->setText("Verification Failed");
            ui->lblVerificationStatus->setText("FAILED");
            ui->lblVerificationStatus->setStyleSheet(
                "color:#DC2626;"
                "font-weight:700;");
            ui->lblVerificationDescription->setText(
                "Integrity verification failed.");

            QMessageBox::warning(this,
                                 "FileFlock",
                                 "Transfer completed, but verification failed.");
        }
    }
    else
    {
        ui->lblTransferState->setText("Transfer incomplete");

        QMessageBox::warning(this,
                             "FileFlock",
                             "Transfer incomplete.");
    }
}

void MainWindow::pauseTransfer()
{
    QMessageBox::information(
        this,
        "FileFlock Beta",
        "Pause and Resume will be available in FileFlock 1.0.\n\n"
        "The transfer engine has already been designed to support this feature.");
}

void MainWindow::cancelTransfer()
{
    QMessageBox::information(
        this,
        "FileFlock Beta",
        "Cancel Transfer will be available in FileFlock 1.0.\n\n"
        "Current Beta focuses on verified file transfers.");
}

void MainWindow::openDestination()
{
    if (destinationPath.isEmpty())
    {
        QMessageBox::warning(
            this,
            "FileFlock",
            "No destination folder selected.");
        return;
    }

    QDesktopServices::openUrl(
        QUrl::fromLocalFile(destinationPath));
}

void MainWindow::openQueue()
{
    QMessageBox::information(
        this,
        "FileFlock Beta",
        "Transfer Queue will be available in FileFlock 1.0.\n\n"
        "Future versions will support multiple simultaneous transfers.");
}

MainWindow::~MainWindow()
{
    delete ui;
}