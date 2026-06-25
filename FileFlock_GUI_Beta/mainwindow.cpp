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

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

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
    QMessageBox::information(this,
                             "FileFlock",
                             "Pause will be connected after threaded transfer is added.");
}

void MainWindow::cancelTransfer()
{
    QMessageBox::information(this,
                             "FileFlock",
                             "Cancel will be connected after threaded transfer is added.");
}

void MainWindow::openDestination()
{
    if (destinationPath.isEmpty())
    {
        QMessageBox::warning(this,
                             "FileFlock",
                             "No destination folder selected.");
        return;
    }

    QDesktopServices::openUrl(QUrl::fromLocalFile(destinationPath));
}

void MainWindow::openQueue()
{
    QMessageBox::information(this,
                             "FileFlock",
                             "Queue view will be added in a later Beta build.");
}

MainWindow::~MainWindow()
{
    delete ui;
}