#include "lattmainwindow.h"
#include "ui_lattmainwindow.h"
#include "qcompile.h"
#include <QDir>
#include <QEventLoop>
#include <QFileDialog>
#include <QLabel>
#include <QMessageBox>
#include <QSaveFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QDesktopServices>
// cppcheck-suppress missingIncludeSystem
#include <QStandardPaths>
#include <QProcess>
#include <QDebug>

/* Lattic GUI constructor */
lattMainWindow::lattMainWindow(QWidget *parent) : QMainWindow(parent) {
    lattui.setupUi(this);
    advancedText = "#";
    lattExePath.clear();
    lblResult = new QLabel(this);              // unlike a message it stays until the next lattice
    lattui.statusBar->addWidget(lblResult, 1);
    lblResult->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred); // no wider window for a long name

    //form control signals
    connect(lattui.checkBox_UseInputFile, SIGNAL(toggled(bool)), this, SLOT(checkInput()));
    connect(lattui.checkBox_Advanced, SIGNAL(toggled(bool)), this, SLOT(checkAdvanced()));
    connect(lattui.btn_inpGetFile, SIGNAL(pressed()), this, SLOT(pressedInputBtn()));
    connect(lattui.btn_inpAdvanced, SIGNAL(pressed()), this, SLOT(chooseLatt()));
    connect(lattui.btn_output, SIGNAL(pressed()), this, SLOT(pressedOutputBtn()));
    connect(lattui.btn_Generate, SIGNAL(pressed()), this, SLOT(Go()));
    connect(lattui.lineInput, SIGNAL(textEdited(QString)), this, SLOT(updateInput()));
    connect(lattui.lineOutput, SIGNAL(textEdited(QString)), this, SLOT(updateOutput()));
    connect(lattui.checkBox_d, SIGNAL(toggled(bool)), this, SLOT(checkLimitUC()));
    connect(lattui.buttonBox_Script, SIGNAL(clicked(QAbstractButton*)),this, SLOT(updateScript()));
    connect(lattui.btn_scriptFile, SIGNAL(clicked()), this, SLOT(loadScript()));

    //menu action signals
    connect(lattui.actionAbout, SIGNAL(triggered()), this, SLOT(actionAbout()));
    connect(lattui.action_Documentation, SIGNAL(triggered()), this, SLOT(actionHelp()));
    connect(lattui.action_Generate, SIGNAL(triggered()), this, SLOT(Go()));
    connect(lattui.action_Import, SIGNAL(triggered()), this, SLOT(pressedInputBtn()));
    connect(lattui.action_Quit, SIGNAL(triggered()), this, SLOT(close()));
    connect(lattui.action_Settings, SIGNAL(triggered()), this, SLOT(actionSettings()));
    connect(lattui.action_Update, SIGNAL(triggered()), this, SLOT(actionUpdate()));

    //initialise GUI (anything else)
    initGui();
}

lattMainWindow::~lattMainWindow()
{
    saveSettings();
    //delete lattui;
}

void lattMainWindow::checkInput() {
    //update UI after user pressed checkbox
    bool b =  lattui.checkBox_UseInputFile->isChecked();
    lattui.lblInput->setEnabled(b);
    lattui.lineInput->setEnabled(b);
    lattui.groupCrystal->setDisabled(b);
    lattui.group_hkl->setDisabled(b);
}

void lattMainWindow::checkAdvanced() {
    // show advanced dialog
    QString title = LATTWINDOWTITLE;
    if (!lattui.checkBox_Advanced->isChecked()) {
        //setMaximumHeight();
        setMaximumWidth(lattui.groupFileIO->width()+20);
        resize(maximumWidth(), height());
        setWindowTitle(title);
    } else {
        //setMaximumHeight();
        setMaximumWidth(lattui.groupFileIO->width()+20 + lattui.textEdit_Script->width() + 20);
        resize(maximumWidth(), height());
        setWindowTitle(title.append(" (Advanced)"));
    }
}

void lattMainWindow::checkLimitUC() {
    // allow update of limit spinbox
    lattui.doubleSpinBox_d->setEnabled(lattui.checkBox_d->isChecked());
}

/* Keep the place of the program latt for the next start. */
void lattMainWindow::keepLattPath() {
    QSettings settings;
    settings.beginGroup("EXTERNAL_PATHS");
    settings.setValue("lattExePath", lattExePath);
    settings.endGroup();
}

/* Find the program latt: the place chosen earlier, beside this program, or on the search path. */
bool lattMainWindow::findLatt() {
    if (QFileInfo(lattExePath).isExecutable() && !QFileInfo(lattExePath).isDir()) {
        return true;
    }
    lattExePath = QStandardPaths::findExecutable("latt", QStringList(QCoreApplication::applicationDirPath()));
    if (lattExePath.isEmpty()) {
        lattExePath = QStandardPaths::findExecutable("latt");
    }
    if (lattExePath.isEmpty()) {
        chooseLatt();
    }
    return !lattExePath.isEmpty();
}

/* Write a copy. It only replaces an existing file when it is committed. */
static bool writeCopy(const QString &from, QSaveFile &target) {
    QFile source(from);
    return source.open(QIODevice::ReadOnly) && source.size() > 0 && target.open(QIODevice::WriteOnly)
           && target.write(source.readAll()) == source.size() && target.flush();
}

int lattMainWindow::Go() {
    /* latt -h <h> -k <k> -l <l> -a <a> -c <c> -t <type> [-d <radius>] [-n <atom>] -o <output>
     * latt -i <input> -o <output>
     * QProcess passes each argument as it is, blanks included.
     */
    const QString input = lattui.lineInput->text();
    const QString output = lattui.lineOutput->text();
    QStringList args;

    lattui.statusBar->clearMessage();       // it would cover the result
    lblResult->clear();
    lblResult->setToolTip(QString());
    if (output.isEmpty() || !QFileInfo(output).dir().exists()) {
        QMessageBox::warning(this, tr("Lattice GUI"),
                             output.isEmpty() ? tr("Please choose an output file.")
                                              : tr("The folder of the output file does not exist:\n%1").arg(output));
        return -2;
    }

    if (lattui.checkBox_UseInputFile->isChecked()) {
        const QString path = QFileInfo(input).canonicalFilePath();
        if (!QFileInfo(input).isFile()) {
            QMessageBox::warning(this, tr("Lattice GUI"), tr("The input file does not exist:\n%1").arg(input));
            return -1;
        }
        if (path == QFileInfo(output).canonicalFilePath() || path == QFileInfo(output + ".inf").canonicalFilePath()) {
            QMessageBox::warning(this, tr("Lattice GUI"), tr("The output would replace the input file:\n%1").arg(input));
            return -2;
        }
        args << "-i" << path;
    } else {
        args << "-h" << QString::number(lattui.dblspin_h->value());
        args << "-k" << QString::number(lattui.dblspin_k->value());
        args << "-l" << QString::number(lattui.dblspin_l->value());
        args << "-a" << QString::number(lattui.doubleSpinBox_a->value());
        args << "-c" << QString::number(lattui.doubleSpinBox_c->value());
        args << "-t" << lattui.comboPacking->currentText();
        if (!lattui.lineModel->text().trimmed().isEmpty()) {
            args << "-n" << lattui.lineModel->text().trimmed().replace(" ", "_");
        }
    }
    if (lattui.checkBox_d->isChecked()) {
        args << "-d" << QString::number(lattui.doubleSpinBox_d->value());
    }

    // script for Jmol, written to the comment line of the output
    if (lattui.checkBox_Advanced->isChecked() && !advancedText.isEmpty() && advancedText != "#") {
        args << "-s" << (advancedText.startsWith("jmolscript:") ? advancedText : "jmolscript:" + advancedText);
    }

    if (!findLatt()) {
        return -4;
    }

    // latt writes into a temporary folder, so that a failure does not change existing files
    QTemporaryDir folder;
    const QString result = folder.filePath("lattice.xyz");
    args << "-o" << result;

    // The window stays alive while latt runs, but does not start it a second time.
    QProcess latt;
    QEventLoop running;
    connect(&latt, SIGNAL(finished(int,QProcess::ExitStatus)), &running, SLOT(quit()));
    latt.setStandardInputFile(QProcess::nullDevice());
    latt.setStandardOutputFile(QProcess::nullDevice());
    lattui.centralWidget->setEnabled(false);
    lattui.action_Generate->setEnabled(false);
    latt.start(lattExePath, args);
    if (latt.waitForStarted()) {
        running.exec();
    }
    lattui.centralWidget->setEnabled(true);
    lattui.action_Generate->setEnabled(true);
    if (latt.state() != QProcess::NotRunning) {     // the window was closed
        latt.kill();
        latt.waitForFinished();
        return -3;
    }

    if (latt.error() == QProcess::FailedToStart || latt.exitStatus() != QProcess::NormalExit || latt.exitCode() != 0) {
        QString reason = QString::fromLocal8Bit(latt.readAllStandardError()).trimmed();
        QMessageBox::warning(this, tr("Lattice GUI"),
                             tr("latt could not calculate this lattice.\n%1")
                             .arg(reason.isEmpty() ? latt.errorString() : reason));
        return -3;
    }
    // both files or none
    QSaveFile atoms(output), information(output + ".inf");
    if (!writeCopy(result, atoms) || !writeCopy(result + ".inf", information)
        || !information.commit() || !atoms.commit()) {
        QMessageBox::warning(this, tr("Lattice GUI"), tr("The atoms could not be written to\n%1").arg(output));
        return -2;
    }
    lblResult->setText(lblResult->fontMetrics().elidedText(tr("Written: %1").arg(QFileInfo(output).fileName()),
                                                           Qt::ElideMiddle, lblResult->width()));
    lblResult->setToolTip(output);
    return 0;
}

void lattMainWindow::initGui() {
    loadSettings();
    checkInput();
    checkAdvanced();
    checkLimitUC();
}

void lattMainWindow::loadSettings() {
    QSettings settings;
    settings.setFallbacksEnabled(FALLBACK_SETTING);

    settings.beginGroup("MAIN_WINDOW");
    restoreGeometry(settings.value("mainWindowGeometry").toByteArray());
    restoreState(settings.value("mainWindowState").toByteArray());
    settings.endGroup();

    settings.beginGroup("EXTERNAL_PATHS");
    lattExePath = settings.value("lattExePath", lattExePath).toString();
    settings.endGroup();

    settings.beginGroup("USER_DEFINED");
    lattui.checkBox_Advanced->setChecked(settings.value("chkAdvanced", lattui.checkBox_Advanced->isChecked()).toBool());
    lattui.checkBox_d->setChecked(settings.value("chkd", lattui.checkBox_d->isChecked()).toBool());
    lattui.checkBox_UseInputFile->setChecked(settings.value("chkUseInput", lattui.checkBox_UseInputFile->isChecked()).toBool());
    lattui.comboPacking->setCurrentIndex(settings.value("packing", lattui.comboPacking->currentIndex()).toInt());
    lattui.dblspin_h->setValue(settings.value("h", lattui.dblspin_h->value()).toDouble());
    lattui.dblspin_k->setValue(settings.value("k", lattui.dblspin_k->value()).toDouble());
    lattui.dblspin_l->setValue(settings.value("l", lattui.dblspin_l->value()).toDouble());
    lattui.doubleSpinBox_a->setValue(settings.value("a", lattui.doubleSpinBox_a->value()).toDouble());
    lattui.doubleSpinBox_c->setValue(settings.value("c", lattui.doubleSpinBox_c->value()).toDouble());
    lattui.doubleSpinBox_d->setValue(settings.value("d", lattui.doubleSpinBox_d->value()).toDouble());
    lattui.lineInput->setText(settings.value("inputFile", lattui.lineInput->text()).toString());
    lattui.lineOutput->setText(settings.value("outputFile", lattui.lineOutput->text()).toString());
    lattui.lineModel->setText(settings.value("model", lattui.lineModel->text()).toString());
    advancedText = settings.value("jmolScript", advancedText).toString();
    settings.endGroup();

}

void lattMainWindow::saveSettings() {
    QSettings settings;
    settings.setFallbacksEnabled(FALLBACK_SETTING);

    settings.beginGroup("MAIN_WINDOW");
    settings.setValue("mainWindowGeometry", saveGeometry());
    settings.setValue("mainWindowState", saveState());
    settings.endGroup();

    // leave for user dialog
    /*
    settings.beginGroup("EXTERNAL_PATHS");
    settings.setValue("lattExePath",lattExePath);
    settings.endGroup();
    */

    settings.beginGroup("USER_DEFINED");
    settings.setValue("chkAdvanced", lattui.checkBox_Advanced->isChecked());
    settings.setValue("chkd", lattui.checkBox_d->isChecked());
    settings.setValue("chkUseInput", lattui.checkBox_UseInputFile->isChecked());
    settings.setValue("packing", lattui.comboPacking->currentIndex());
    settings.setValue("h", lattui.dblspin_h->value());
    settings.setValue("k", lattui.dblspin_k->value());
    settings.setValue("l", lattui.dblspin_l->value());
    settings.setValue("a", lattui.doubleSpinBox_a->value());
    settings.setValue("c", lattui.doubleSpinBox_c->value());
    settings.setValue("d", lattui.doubleSpinBox_d->value());
    settings.setValue("inputFile", lattui.lineInput->text());
    settings.setValue("outputFile", lattui.lineOutput->text());
    settings.setValue("model", lattui.lineModel->text());
    settings.setValue("jmolScript", advancedText);
    settings.endGroup();

}

QString lattMainWindow::AdvancedScript(QString rawScript) {
    return rawScript;
}

void lattMainWindow::addScript(QString script, QString filePath) {
    //!TODO
    script = filePath;
    filePath = script;
    
}


void lattMainWindow::updateH() {

}

void lattMainWindow::updateK() {

}

void lattMainWindow::updateL() {

}

void lattMainWindow::updateA() {

}

void lattMainWindow::updateC() {

}

void lattMainWindow::updateInputMethod() {

}

void lattMainWindow::updateStructure() {

}

void lattMainWindow::updateModel() {

}

void lattMainWindow::updateInput() {
    QFileInfo fi(lattui.lineInput->text());
    if (!fi.isFile()) {
        lattui.statusBar->showMessage("Invalid input file!");
    } else {
        lattui.statusBar->showMessage("");
    }
}

void lattMainWindow::updateOutput() {
    QFileInfo fi(lattui.lineInput->text());
    if (!fi.dir().exists()) {
        lattui.lineOutput->setStatusTip("Invalid output directory!");
    }
}

QString lattMainWindow::AdvancedXYZ() {
    return "#";
}

/* Choose the program latt. */
void lattMainWindow::chooseLatt() {
    const QString path = QFileDialog::getOpenFileName(this, tr("Where is the program latt?"),
                                                      lattExePath.isEmpty() ? QCoreApplication::applicationDirPath()
                                                                            : lattExePath);
    if (!path.isEmpty()) {
        lattExePath = path;
        keepLattPath();
    }
}

QString lattMainWindow::pressedInputBtn() {
    QFileDialog dialog;
    QFileInfo fi(lattui.lineInput->text());
    QDir dir(fi.canonicalFilePath());
    if (!dir.exists()) {
        dir.setPath(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation));
    }
    QString ret = dialog.getOpenFileName(0, "Select Input File...", dir.canonicalPath(), "Lattice Input Files (*.latt *.lat *.inp *.bul)");
    //dialog.exec()
    lattui.lineInput->setText(ret);
    return "#";
}

QString lattMainWindow::pressedOutputBtn() {
    QFileDialog dialog;
    QFileInfo fi(lattui.lineOutput->text());
    QDir dir(fi.canonicalFilePath());
    if (!dir.exists()) {
        dir.setPath(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation));
    }
    QString ret = dialog.getSaveFileName(0, "Save As...", dir.canonicalPath(), "xyz File (*.xyz)");
    //dialog.exec()
    lattui.lineOutput->setText(ret);
    return "#";
}

void lattMainWindow::closeEvent(QCloseEvent *event) {
    //saveSettings();
    event->accept();
}

/* update script in memory */
void lattMainWindow::updateScript() {

    QString script = lattui.textEdit_Script->toPlainText();
    QStringList scriptLines = script.split("\n");
    QString line;
    script.clear();
    foreach(line, scriptLines) {
        if (!line.isEmpty() && !line.startsWith("#")) {
            while (line.contains("#")) {
                line.chop(1);
            }
            line.remove("\n");
            line.append(";");
            script.append(line);
        }
    }
    advancedText = script;
    qDebug() << "jmolscript: " << advancedText;
}

/* Load script from file */
void lattMainWindow::loadScript() {

}

/********************************************************
 *                      ACTIONS                         *
 ********************************************************/


/* show about widget */
void lattMainWindow::actionAbout() {
    QString title = "About " + QCoreApplication::applicationName();
    QString description = __APPDESCRIPTION__;
    description.append("\n\n");
    description.append("Version: " + QCoreApplication::applicationVersion() + "\n");
    description.append("Author: ").append(__APPAUTHOR__).append("\n");
    description.append("Contact: ").append(__APPCONTACT__).append("\n");
    QString contrib = __CONTRIBUTORS__;
    if (!contrib.isEmpty() && ! contrib.isNull()) {
        description.append("Contributors:").append(__CONTRIBUTORS__).append("\n");
    }
    description.append("\n").append(__APPNOTES__).append("\n\n");
    description.append("Compiled ");
    description.append("by ").append(__USER__).append("@").append(__HOST__).append(" \n");
    description.append("at ").append(__TIME__).append(" on ").append(__DATE__).append("\n");
    description.append("using ");
    description.append("");
    description.append(" for ").append(__OS__);
    description.append("\n(Qt Version ").append(QT_VERSION_STR);
    QString depends = __DEPENDS__;
    if (!depends.isEmpty() && !depends.isNull()) {
        description.append("\n").append(depends);
    }
    description.append(")");
    QMessageBox about;
    QIcon winIcon(":/help-contents.png");
    QPixmap pixmap(":lattice.png");
    about.setIconPixmap(pixmap);
    about.setWindowIcon(winIcon);
    about.setText(description);
    about.setWindowTitle(title);
    about.exec();
}

/* handle help - maybe html? */
void lattMainWindow::actionHelp() {
    QMessageBox msg;
    msg.setWindowTitle("Help");
    msg.setText("There is no help at this time - sorry...");
    msg.exec();
}

void lattMainWindow::actionUpdate() {

}

void lattMainWindow::actionSettings() {

}
