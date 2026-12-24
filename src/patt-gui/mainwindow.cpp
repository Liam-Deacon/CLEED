#include "mainwindow.hpp"
#include "ui_mainwindow.h"
#include "qcompile.hpp"
#include "calculations.hpp"
#include "model.hpp"
#include "preferences.hpp"
#include "lattice.hpp"

#ifndef _USE_MATH_DEFINES
    #define _USE_MATH_DEFINES
#endif
#include <math.h>
#ifndef M_PI
    #define M_PI 3.14159265358979323846
#endif

#include <QBuffer>
#include <QClipboard>
#include <QDebug>
#include <QDesktopServices>
#include <QFileDialog>
#include <QMessageBox>
#include <QMenu>
#include <QImageWriter>
#include <QPageSize>
#include <QPdfWriter>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
// cppcheck-suppress missingIncludeSystem
#include <QStandardPaths>
#if QT_VERSION >= 0x040300
	#include <QtSvg/QSvgGenerator>
 #endif
#include <QUrl>

#include <QGraphicsItem>
#include <QGraphicsTextItem>
#include <QPalette>
#include <QPolygon>
#include <QGraphicsPolygonItem>
#include <QGraphicsPathItem>
#include "qtarrowitem.hpp"


#include "paintdialog.hpp"


MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    setupMenus(ui);
    setupActions(ui);

    zoom = 1.;

    /* mobile operating systems should calculate less spots */
    #if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
        this->imax = 5;
    #else
        this->imax = 10;
    #endif

}

MainWindow::~MainWindow()
{
    delete ui;
}

int MainWindow::actionOpen()
{
    const QString defaultDir = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    QString defaultFilter = tr("Pattern (*.patt)");
    QString fileName = QFileDialog::getOpenFileName(this, tr("Open File"),
                                                    defaultDir,
                                                    tr("Pattern (*.patt);;Text Files(*.txt);;All Files (*.*)"),
                                                    &defaultFilter);
    loadFile(fileName);

    return 0;
}


void MainWindow::actionAddStructure()
{

}


void MainWindow::actionAbout()
{
    /* About Pattern dialog */

    QString title = "About " + QCoreApplication::applicationName();
    QString description = __APPDESCRIPTION__;
    description.append("\n\n");
    description.append("Version: " + QCoreApplication::applicationVersion() + "\n");
    description.append("Author: ").append(__APPAUTHOR__).append("\n");
    description.append("Email: ").append(__APPEMAIL__).append("\n");
    QString contrib = __CONTRIBUTORS__;
    if (!contrib.isEmpty() && ! contrib.isNull()) {
        description.append("Contributors:").append(__CONTRIBUTORS__).append("\n");
    }
    description.append("\n").append(__APPNOTES__).append("\n\n");
    description.append("Compiled ");
    description.append("by ").append(__USER__).append("@").append(__HOST__).append("\n");
    description.append("Time-stamp: ").append(__TIME__).append(" on ").append(__DATE__).append("\n");
    description.append("Platform: ").append(__OS__).append("\n");
    description.append("Qt Version: ").append(QT_VERSION_STR);
    QString depends = __DEPENDS__;
    if (!depends.isEmpty() && !depends.isNull() && depends.compare(QT_VERSION_STR)) {
        description.append("\n(").append(depends).append(")");
    }
    QMessageBox about;
    QIcon winIcon(":/info_16x32.png");
    QPixmap pixmap(":/pattern_128x128.png");
    about.setIconPixmap(pixmap);
    about.setWindowIcon(winIcon);
    about.setText(description);
    about.setWindowTitle(title);
    about.exec();
}

void MainWindow::actionContact()
{
    //Open email client for app contact
    //openUrl is static method of class QDesktopServices, so no need to create instance of it.
    QDesktopServices::openUrl(QUrl(QString("mailto: %1?subject=%2 feedback&body=").arg(__APPEMAIL__).arg(__APPNAME__)));
}


void MainWindow::actionCopy()
{
    QGuiApplication::clipboard()->setPixmap(ui->graphicsView->viewport()->grab());
}


int MainWindow::actionExport()
{
    /* Export QGraphicsView as image using QPrinter */

    return 0;
}

void MainWindow::actionModelInput()
{
    Model *model = new Model(this);
    model->show();
}

void MainWindow::actionPrefences()
{
    preferences *prefs = new preferences;
    prefs->show();
}


/* Endings of the pictures which can be written. Some need a plugin of Qt. */
static QStringList pictureEndings()
{
    QStringList endings;
    foreach(const QString &ending, QStringList() << "bmp" << "jpg" << "pdf" << "png" << "svg" << "tif")
        if (ending == "pdf" || ending == "svg" || QImageWriter::supportedImageFormats().contains(ending.toLatin1()))
            endings.append(ending);
    return endings;
}


int MainWindow::actionSave()
{
    QFileDialog dialog(this, tr("Save As..."), QStandardPaths::writableLocation(QStandardPaths::PicturesLocation));
    QStringList filters;
    foreach(const QString &ending, pictureEndings())
        filters.append(tr("%1 picture (*.%2)").arg(ending.toUpper(), ending));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setNameFilters(filters);

    // a name without an ending gets the one of the selected format
    dialog.setDefaultSuffix("png");
    dialog.selectNameFilter(filters.at(pictureEndings().indexOf("png")));
    connect(&dialog, &QFileDialog::filterSelected, &dialog, [&dialog](const QString &filter) {
        dialog.setDefaultSuffix(filter.section("*.", 1).remove(')'));
    });

    if (dialog.exec() != QDialog::Accepted)
        return 0;
    return savePicture(dialog.selectedFiles().first()) ? 0 : -1;
}


/* Write the visible part of the pattern. The ending of the name selects the format.
 * An existing file is only replaced if everything could be written. */
bool MainWindow::savePicture(const QString &fileName)
{
    QGraphicsView *view = ui->graphicsView;
    const QSize size = view->viewport()->size();
    const QString ending = QFileInfo(fileName).suffix().toLower();
    QBuffer data;                           // Qt does not report all errors when it writes a svg or pdf file
    QSaveFile file(fileName);
    bool written = false;

    if (pictureEndings().contains(ending) && data.open(QIODevice::WriteOnly))
    {
        QPainter painter;
        if (ending == "svg")
        {
            QSvgGenerator svg;
            svg.setOutputDevice(&data);
            svg.setResolution(logicalDpiX());           // size of the labels as in the window
            svg.setSize(size);
            svg.setViewBox(QRect(QPoint(0, 0), size));
            svg.setTitle(QFileInfo(curFile).fileName());
            written = painter.begin(&svg);
            view->render(&painter);
            written = painter.end() && written;
        }
        else if (ending == "pdf")
        {
            QPdfWriter pdf(&data);
            pdf.setPageSize(QPageSize(size, QPageSize::Point));
            pdf.setPageMargins(QMarginsF(0, 0, 0, 0));
            written = painter.begin(&pdf);
            view->render(&painter);
            written = painter.end() && written;
        }
        else
        {
            QImage image(2 * size, QImage::Format_RGB32);
            image.fill(Qt::white);
            painter.begin(&image);
            painter.setRenderHint(QPainter::Antialiasing);
            view->render(&painter);
            painter.end();
            written = image.save(&data, ending.toLatin1());
        }
        written = written && file.open(QIODevice::WriteOnly)
                  && file.write(data.data()) == data.size() && file.commit();
    }

    if (written)
        ui->statusBar->showMessage(tr("Saved \"%1\"").arg(QFileInfo(fileName).fileName()), 2000);
    else
        QMessageBox::warning(this, tr("Save As"),
                             tr("Cannot write \"%1\".\nPossible endings are %2.")
                             .arg(fileName, pictureEndings().join(", ")));
    return written;
}


void MainWindow::actionTranslate(QPointF translation)
{
    ui->graphicsView->translate(translation.x(), translation.y());
}


void MainWindow::actionZoom(bool state)
{
    if (state)
    {
        ui->graphicsView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        ui->graphicsView->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    }
    else
    {
        ui->graphicsView->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        ui->graphicsView->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    }
}


void MainWindow::actionZoom(int steps)
{

    #if defined(Q_OS_ANDROID) || defined(Q_OS_IOS) //mobile platform => less zoom out
        double scaleFactor = 0.1;
        const qreal minFactor = 0.1;
        const qreal maxFactor = 10.0;
    #else
        double scaleFactor = 0.1;
        const qreal minFactor = 0.1;
        const qreal maxFactor = 1.9;
    #endif

    qreal zoomFactor = 1;
    if (steps > 0)
    {
        if (zoom < maxFactor)
        {
            zoom += scaleFactor;
            zoomFactor = 1.1;
        }
    }
    else
    {
        if (zoom > minFactor+scaleFactor)
        {
            zoom -= scaleFactor;
            zoomFactor = 0.9;
        }
    }

    ui->graphicsView->scale(zoomFactor, zoomFactor);
    ui->statusBar->showMessage("Zoom: " + QString::number(zoom) + "x", 500);
}

/* Two numbers at the beginning of a line */
static bool readNumbers(const QString &line, qreal &first, qreal &second)
{
    bool firstOk = false, secondOk = false;
    first = line.section(' ', 0, 0).toDouble(&firstOk);
    second = line.section(' ', 1, 1).toDouble(&secondOk);
    return firstOk && secondOk && qIsFinite(first) && qIsFinite(second);
}


/* Read a pattern in the same way as the program patt: lattice vectors, radius, number of
 * domains, and for each domain either two lines with a matrix, or a rotation (R120) or mirror
 * line (Sx, Sy) which is applied to the domain before. Returns a description of the error. */
static QString readPattern(QTextStream &in, Lattice &lattice, QList<Domain> &domains)
{
    QStringList lines;                      // without comments and empty lines
    while (!in.atEnd())
    {
        const QString line = in.readLine().simplified();
        if (!line.isEmpty() && !line.startsWith('#') && !line.startsWith('c'))
            lines.append(line);
    }

    qreal x[2], y[2];
    for (int i = 0; i < 2; i++)
        if (!readNumbers(lines.value(i), x[i], y[i]))
            return "no lattice vectors";
    const qreal area = fabs(x[0] * y[1] - x[1] * y[0]);
    const qreal squares = x[0] * x[0] + y[0] * y[0] + x[1] * x[1] + y[1] * y[1];
    if (!qIsFinite(squares) || !(area > 1e-6 * squares))    // the unit of length is arbitrary
        return "the lattice vectors are parallel, or not usable";
    if (squares > 1000 * area)
        return "the unit cell is too narrow";
    QPointF a1(x[0], y[0]), a2(x[1], y[1]);
    lattice = Lattice(a1, a2);

    const QRegularExpressionMatch count = QRegularExpression("^\\+?[0-9]{1,6}").match(lines.value(3));
    if (!count.hasMatch())
        return "no number of domains";
    const int number = count.captured().toInt();    // 0: only the substrate

    const QRegularExpression rotation("^R ?([-+]?[0-9.]+(?:[eE][-+]?[0-9]+)?)"), mirror("^S ?([xy])");
    SuperLattice superLattice;
    int next = 4;
    while (domains.count() < number)
    {
        const QString line = lines.value(next++);
        QString operation;                  // empty for a matrix
        Matrix2x2 matrix;
        if (rotation.match(line).hasMatch())
        {
            bool ok = false;
            operation = "R" + rotation.match(line).captured(1);
            if (!qIsFinite(operation.mid(1).toDouble(&ok)) || !ok)
                return "no valid angle in the line " + line;
        }
        else if (mirror.match(line).hasMatch())
            operation = "S" + mirror.match(line).captured(1);
        else if (readNumbers(line, matrix.m[0][0], matrix.m[0][1])
                 && readNumbers(lines.value(next++), matrix.m[1][0], matrix.m[1][1])
                 && fabs(matrix.determinant()) > 1e-6)
        {
            if (!(fabs(matrix.determinant()) <= 1e6))
                return "the unit cell of the superstructure is too large";
            superLattice = SuperLattice(lattice, matrix);
        }
        else
            return QString("no valid domain number %1 of %2").arg(domains.count() + 1).arg(number);
        if (domains.isEmpty() && !operation.isEmpty())
            return "the first domain needs a matrix";
        domains.append(Domain(superLattice, operation));
    }
    return QString();
}


void MainWindow::loadFile(const QString &fileName)
{
    if (fileName.isEmpty())
        return;
    QFile file(fileName);
    if (!file.open(QFile::ReadOnly | QFile::Text)) {
        QMessageBox::warning(this, tr("Recent Files"),
                             tr("Cannot read file %1:\n%2.")
                             .arg(fileName)
                             .arg(file.errorString()));
        return;
    }

    QTextStream in(&file);
    QPointF a1(1, 0), a2(0, 1);
    Lattice lattice(a1, a2);
    QList<Domain> domains;
    const QString error = file.size() > 1000000 ? QString("the file is too large") : readPattern(in, lattice, domains);
    if (!error.isEmpty())
    {
        QMessageBox::warning(this, tr("Open File"),
                             tr("%1 is not the description of a pattern:\n%2.")
                             .arg(QFileInfo(fileName).fileName(), error));
        return;
    }

    QList<SuperLattice> superLattices;
    if (!domains.isEmpty())
        superLattices.append(domains.first().getSuperLattice());
    LatticeStructure model(lattice, superLattices, domains);
    latticeStructures.prepend(model);
    while (latticeStructures.count() > 3)
        latticeStructures.removeLast();

    calculatePattern(model);

    setCurrentFile(fileName);
    statusBar()->showMessage(tr("Loaded \"") +
                             QFileInfo(fileName).fileName() +
                             "\"", 2000);
}

void MainWindow::loadSettings() {
    QSettings settings;
    settings.setFallbacksEnabled(true);

    settings.beginGroup("MAIN_WINDOW");
    restoreGeometry(settings.value("WindowGeometry").toByteArray());
    restoreState(settings.value("WindowState").toByteArray());
    settings.endGroup();

//    settings.beginGroup("EXTERNAL_PATHS");
//    savePath = settings.value("savePath", savePath).toString();
//    settings.endGroup();

    settings.beginGroup("USER_DEFINED");
//    lattui.checkBox_Advanced->setChecked(settings.value("chkAdvanced", lattui.checkBox_Advanced->isChecked()).toBool());
//    lattui.checkBox_d->setChecked(settings.value("chkd", lattui.checkBox_d->isChecked()).toBool());
//    lattui.checkBox_UseInputFile->setChecked(settings.value("chkUseInput", lattui.checkBox_UseInputFile->isChecked()).toBool());
//    lattui.comboPacking->setCurrentIndex(settings.value("packing", lattui.comboPacking->currentIndex()).toInt());
//    lattui.dblspin_h->setValue(settings.value("h", lattui.dblspin_h->value()).toDouble());
//    lattui.dblspin_k->setValue(settings.value("k", lattui.dblspin_k->value()).toDouble());
//    lattui.dblspin_l->setValue(settings.value("l", lattui.dblspin_l->value()).toDouble());
//    lattui.doubleSpinBox_a->setValue(settings.value("a", lattui.doubleSpinBox_a->value()).toDouble());
//    lattui.doubleSpinBox_c->setValue(settings.value("c", lattui.doubleSpinBox_c->value()).toDouble());
//    lattui.doubleSpinBox_d->setValue(settings.value("d", lattui.doubleSpinBox_d->value()).toDouble());
//    lattui.lineInput->setText(settings.value("inputFile", lattui.lineInput->text()).toString());
//    lattui.lineOutput->setText(settings.value("outputFile", lattui.lineOutput->text()).toString());
//    lattui.lineModel->setText(settings.value("model", lattui.lineModel->text()).toString());
//    advancedText = settings.value("jmolScript", advancedText).toString();
    settings.endGroup();

}


void MainWindow::openRecentFile()
{
    QAction *action = qobject_cast<QAction *>(sender());
    if (action)
        loadFile(action->data().toString());
}


void MainWindow::saveFile(const QString &fileName)
{
    QFile file(fileName);
    if (!file.open(QFile::WriteOnly | QFile::Text)) {
        QMessageBox::warning(this, tr("Recent Files"),
                             tr("Cannot write file %1:\n%2.")
                             .arg(fileName)
                             .arg(file.errorString()));
        return;
    }

    QTextStream out(&file);
    QApplication::setOverrideCursor(Qt::WaitCursor);

    //!TODO: output model
    //out << textEdit->toPlainText();



    QApplication::restoreOverrideCursor();

    setCurrentFile(fileName);
    QString message = fileName;
    statusBar()->showMessage( message.prepend("\"").append("\" ").append(tr("saved")), 2000);
}


void MainWindow::saveSettings() {
    QSettings settings;
    settings.setFallbacksEnabled(true);

    settings.beginGroup("MAIN_WINDOW");
    settings.setValue("WindowGeometry", saveGeometry());
    settings.setValue("WindowState", saveState());
    settings.endGroup();

    // leave for user dialog
    /*
    settings.beginGroup("EXTERNAL_PATHS");
    settings.setValue("lattExePath",lattExePath);
    settings.endGroup();
    */

    settings.beginGroup("USER_DEFINED");
    //settings.setValue("chkAdvanced", lattui.checkBox_Advanced->isChecked());
    settings.endGroup();

}


void MainWindow::setupActions(Ui::MainWindow *ui)
{
    /* setup initial main window actions here */
    connect(ui->actionAboutPattern, SIGNAL(triggered()), this, SLOT(actionAbout()));
    connect(ui->actionContact, SIGNAL(triggered()), this, SLOT(actionContact()));
    connect(ui->actionCopy, SIGNAL(triggered()), this, SLOT(actionCopy()));
    connect(ui->actionOpen, SIGNAL(triggered()), this, SLOT(actionOpen()));
    connect(ui->actionSave, SIGNAL(triggered()), this, SLOT(actionSave()));
    connect(ui->actionInput, SIGNAL(triggered()), this, SLOT(actionModelInput()));
    connect(ui->actionPreferences, SIGNAL(triggered()), this, SLOT(actionPrefences()));
    connect(ui->actionRedraw, SIGNAL(triggered()), this, SLOT(drawPattern()));
    connect(ui->actionZoom, SIGNAL(toggled(bool)), this, SLOT(actionZoom(bool)));

    ui->graphicsView->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
}


void MainWindow::setupMenus(Ui::MainWindow *ui)
{
    /* setup additional menus on initialisation here */
    for (int i = 0; i < maxRecentFiles; ++i) {
        recentFileActs[i] = new QAction(this);
        recentFileActs[i]->setVisible(false);
        connect(recentFileActs[i], SIGNAL(triggered()),
                this, SLOT(openRecentFile()));
    }
    for (int i = 0; i < maxRecentFiles; ++i)
        ui->menuOpenRecent->addAction(recentFileActs[i]);
    updateRecentFileActions();
}


void MainWindow::setupToolbar(Ui::MainWindow *ui)
{
    ui->statusBar->font();
}



void MainWindow::setCurrentFile(const QString &fileName)
{
    curFile = fileName;
    setWindowFilePath(curFile);

    QSettings settings;
    settings.setFallbacksEnabled(true);

    QStringList files = settings.value("recentFileList").toStringList();
    files.removeAll(fileName);
    files.prepend(fileName);
    while (files.size() > maxRecentFiles)
        files.removeLast();

    settings.setValue("recentFileList", files);

    foreach (QWidget *widget, QApplication::topLevelWidgets()) {
        MainWindow *mainWin = qobject_cast<MainWindow *>(widget);
        if (mainWin)
            mainWin->updateRecentFileActions();
    }
}


inline QString MainWindow::strippedName(const QString &fullFileName)
{
    return QFileInfo(fullFileName).fileName();
}


void MainWindow::updateRecentFileActions()
{
    /* update the recent files list in menu bar */
    QSettings settings;
    settings.setFallbacksEnabled(true);

    QStringList files = settings.value("recentFileList").toStringList();

    int numRecentFiles = qMin(files.size(), (int)maxRecentFiles);

    for (int i = 0; i < numRecentFiles; ++i) {
        QString text = tr("&%1. %2").arg(i).arg(strippedName(files[i]));
        recentFileActs[i]->setText(text);
        recentFileActs[i]->setData(files[i]);
        recentFileActs[i]->setVisible(true);
    }
    for (int j = numRecentFiles; j < maxRecentFiles; ++j)
        recentFileActs[j]->setVisible(false);

}

void MainWindow::calculateGS()
{

}

void MainWindow::calculateSS()
{

}

void MainWindow::drawPattern()
{
    if (!latticeStructures.isEmpty())
        calculatePattern(latticeStructures[0]);

//    QPainter *painter = new QPainter();
//    painter->setWindow(-200, -200, 200, 200);
//    painter->drawArc(0, 0, 100, 100, 360*16, 1);

//    QGraphicsScene *scene = new QGraphicsScene();
//    ui->graphicsView->setScene(scene);
//    ui->graphicsView->setSceneRect(0, 0, 400, 400);
//    QGraphicsLineItem *line = scene->addLine( QLineF( 0, 0, 200, 200 ) );
//    QBrush brush = QBrush(QColor("blue"), Qt::SolidPattern);
//    QPen pen = QPen(brush, 10, Qt::SolidLine);
//    line->setPen(pen);

//    pen.setStyle(Qt::SolidLine);
//    QGraphicsEllipseItem *circ = scene->addEllipse(200, 200, 200, 200);

}


/* a spot of the lattice with the vectors b1 and b2, at n1*b1 + n2*b2 */
struct Spot {
    int n1, n2;
    QPointF position;
};

/* area of the unit cell */
static qreal area(const QPointF &b1, const QPointF &b2)
{
    return fabs(b1.x() * b2.y() - b1.y() * b2.x());
}

/* radius of the circle with this number of spots, but not more than radius */
static qreal circleOf(qreal spots, qreal cell, qreal radius)
{
    return qMin(radius, sqrt(spots * cell / M_PI));
}

static QVector<Spot> spotsInCircle(const QPointF &b1, const QPointF &b2, qreal radius)
{
    /* the lines n1 = constant have the distance area / |b2| from each other */
    QVector<Spot> spots;
    const qreal square = QPointF::dotProduct(b2, b2);
    const int most = (int)(radius * sqrt(square) / area(b1, b2) + 1e-6);
    radius *= 1 + 1e-9;
    for (int n1 = -most; n1 <= most; n1++)
    {
        /* | n1*b1 + n2*b2 | <= radius */
        const qreal middle = -n1 * QPointF::dotProduct(b1, b2) / square;
        const qreal distance = n1 * area(b1, b2) / sqrt(square);
        const qreal half = sqrt(qMax(0., radius * radius - distance * distance) / square);
        for (int n2 = qCeil(middle - half); n2 <= middle + half; n2++)
        {
            const Spot spot = {n1, n2, n1 * b1 + n2 * b2};
            spots.append(spot);
        }
    }
    return spots;
}

void MainWindow::calculatePattern(LatticeStructure &structure)
{
    QApplication::setOverrideCursor(Qt::WaitCursor);

    Calculations c;

    /* determine scaling */
    qreal radius = 1.1;

    quint8 eV = 0;
    if (eV)
    {
      //calculate radius of Ewald construction at given energy
      long double lambda;
      lambda = sqrt(2*9.11*1.6018*eV)/6.62;
      lambda /= 2*M_PI;
      radius = (qreal) lambda;
    }

    /************/
    /* GS SPOTS */
    /************/

    Lattice lattice = structure.getLattice();
    QList <QPointF> listGS;
    QStringList indicesGS;

    QPointF a[2];
    a[0] = lattice.getBasisVector(0);
    a[1] = lattice.getBasisVector(1);

    qreal magnitude[2];
    magnitude[0] = c.magnitude(a[0].x(), a[0].y());
    magnitude[1] = c.magnitude(a[1].x(), a[1].y());

    radius *= qMax(magnitude[0], magnitude[1]);

    radius = MAX_RADIUS/radius; //scale to radius
    if (a[0].x()*a[1].y() < a[0].y()*a[1].x())
        radius = -radius;       //a left-handed cell: a1* points to the side of a1


    /* calculate GS vectors */
    QPointF a1, a2;
    a1.setX( radius*a[1].y());
    a1.setY(-radius*a[1].x());
    a2.setX(-radius*a[0].y());
    a2.setY( radius*a[0].x());

    /* All spots in a circle are drawn, whatever vectors describe the lattice. With large unit cells
       the circle is smaller: millions of spots would need minutes and gigabytes. */
    const qreal cellGS = area(a1, a2);
    const qreal circle = imax * MAX_RADIUS;

    foreach (const Spot &spot, spotsInCircle(a1, a2, circleOf(MAX_SPOTS, cellGS, circle)))
    {
        listGS.append(spot.position);
        indicesGS.append(QString::number(spot.n1) + "," + QString::number(spot.n2));
    }


    /************/
    /* SS SPOTS */
    /************/

    QList<Domain> domainList = structure.getDomainList();
    QVector <QList <QPointF> > listSS;
    QVector <QStringList> indicesSS;

    listSS.resize(domainList.count());
    indicesSS.resize(domainList.count());


    /* the same circle for all domains */
    qreal density = 0;
    foreach(Domain domain, domainList)
        density += fabs(domain.getSuperLattice().getSuperMatrix().determinant()) / cellGS;
    const qreal circleSS = circleOf(MAX_SPOTS, 1 / density, circle);

    qreal M11 = 1, M12 = 0, M21 = 0, M22 = 1;   /* SS matrix, also of the domain before */

    /* loop over domains */
    for(int i_dom = 0; i_dom < domainList.count(); i_dom++)
    {

        Domain domain = domainList[i_dom];

        /* setup superlattice */
        SuperLattice superLattice = domain.getSuperLattice();
        Matrix2x2 ssMatrix = superLattice.getSuperMatrix();

        qreal m11, m12, m21, m22;           /* used SS matrix */
        qreal N11, N12, N21, N22;           /* Rotation  matrix */
        qreal phi;                          /* Rotation angle */

        qreal aux2;


        /* setup SS matrix */

        QString operation = domain.getDomainOp();
        if (operation.isEmpty())
        {
            M11 = ssMatrix.m[0][0];
            M12 = ssMatrix.m[0][1];
            M21 = ssMatrix.m[1][0];
            M22 = ssMatrix.m[1][1];
        }

        /* matrix */
        qreal det;

        if (operation.startsWith('R'))
        {
            const QString lineBuffer = operation.mid(1);
            phi = lineBuffer.toDouble();
            phi *= M_PI/180;
            det  = a[0].x()*a[1].y() - a[0].y()*a[1].x();
            aux2 = (a[0].x()*a[1].x() + a[0].y()*a[1].y()) / det;

            N11 = cos(phi) - aux2*sin(phi);
            N12 = sin(phi) * (magnitude[0] * magnitude[0]) / det;
            N21 = -sin(phi)* (magnitude[1] * magnitude[1]) / det;
            N22 = cos(phi) + aux2*sin(phi);

            m11 = M11*N11 + M12*N21;
            m12 = M11*N12 + M12*N22;
            m21 = M21*N11 + M22*N21;
            m22 = M21*N12 + M22*N22;

            M11 = m11; M12 = m12; M21 = m21; M22 = m22;

            qDebug() << "Rotation operation: " << operation;

        } else if (operation.startsWith('S'))
        {
            QString lineBuffer = operation;
            det  = a[0].x()*a[1].y() - a[0].y()*a[1].x();
            aux2 = (a[0].x()*a[1].y() + a[0].y()*a[1].x()) / det;

            if (lineBuffer.at(1) == 'x')
            {
                N11 = aux2;
                N12 = -2 * a[0].x()*a[0].y() / det;
                N21 =  2 * a[1].x()*a[1].y() / det;
                N22 = -aux2;
            }
            if (lineBuffer.at(1) == 'y')
            {
                N11 = -aux2;
                N12 =  2 * a[0].x()*a[0].y() / det;
                N21 = -2 * a[1].x()*a[1].y() / det;
                N22 = aux2;
            }

            m11 = M11*N11 + M12*N21;
            m12 = M11*N12 + M12*N22;
            m21 = M21*N11 + M22*N21;
            m22 = M21*N12 + M22*N22;

            M11 = m11; M12 = m12; M21 = m21; M22 = m22;

            qDebug() << "Mirror operation: " << operation;

        } else {
            /* default matrix operation */
            m11 = M11; m12 = M12; m21 = M21; m22 = M22;
            N11 = N22 = 1.; N12 = N21 = 0.;
        }

        /* commensurate or not? */
        bool comm = !( ( fabs(m11) - (int)(fabs(m11)+0.1) > 0.05) ||
                       ( fabs(m12) - (int)(fabs(m12)+0.1) > 0.05) ||
                       ( fabs(m21) - (int)(fabs(m21)+0.1) > 0.05) ||
                       ( fabs(m22) - (int)(fabs(m22)+0.1) > 0.05) );

        /* det of matrix */
        det  = m11*m22 - m12*m21;
        qreal aux1 = 1/det;
        det = fabs(det);

        /* the matrix in whole numbers. The determinant is negative for a mirrored domain. */
        const qint64 M_int[2][2] = {{qRound64(m11), qRound64(m12)}, {qRound64(m21), qRound64(m22)}};
        const qint64 det_int = M_int[0][0] * M_int[1][1] - M_int[0][1] * M_int[1][0];
        if (det_int == 0)
            comm = false;
        qDebug() << "Commensurate: " << comm;

        QPointF b[2];
        b[0].setX(aux1 *(m22*a1.x() - m21*a2.x()));
        b[0].setY(aux1 *(m22*a1.y() - m21*a2.y()));
        b[1].setX(aux1 *(m11*a2.x() - m12*a1.x()));
        b[1].setY(aux1 *(m11*a2.y() - m12*a1.y()));

        /* print info */
        printf("%d:\tDet: %.1f\n",i_dom+1, det);
        printf("N = (%5.1f %5.1f)\n", N11, N12);
        printf("    (%5.1f %5.1f)\n", N21, N22);
        printf("M = (%5.1f %5.1f)\t(M^-1)t = (%5.2f %5.2f)",
              m11,  m12,              aux1*m22,-aux1*m21);
        printf("\tb1* = (%6.2f)\tb2* = (%6.2f)\n", b[0].x()/radius, b[1].x()/radius);
        printf("    (%5.1f %5.1f)\t          (%5.2f %5.2f)",
              m21,  m22,             -aux1*m12, aux1*m11);
        printf("\t      (%6.2f)\t      (%6.2f)\n", b[0].y()/radius, b[1].y()/radius);

        /* SS spots and their indices */
        foreach (const Spot &spot, spotsInCircle(b[0], b[1], circleSS))
        {
            listSS[i_dom].append(spot.position);

            QString index;      /* empty if the substrate has a spot here */
            if (comm)
            {
                const qint64 ind_1 = spot.n1*M_int[1][1] - spot.n2*M_int[0][1];
                const qint64 ind_2 = spot.n2*M_int[0][0] - spot.n1*M_int[1][0];
                if (ind_1 % det_int != 0 || ind_2 % det_int != 0)
                    index = Calculations::fraction(ind_1, det_int) + ", " + Calculations::fraction(ind_2, det_int);
            }
            else
            {
                const qreal ind_1 = (spot.n1*m22 - spot.n2*m12)*aux1;
                const qreal ind_2 = (spot.n2*m11 - spot.n1*m21)*aux1;
                if (fabs(ind_1 - qRound(ind_1)) >= 0.005 || fabs(ind_2 - qRound(ind_2)) >= 0.005)
                    index = QString::number(ind_1, 'f', 2) + "," + QString::number(ind_2, 'f', 2);
            }
            indicesSS[i_dom].append(index);
        }

    /*
     If the Mii are not integer, the superstructure is incommensurate.
     In this case the multple scattering spots must be calculated
     separately
    */

    if (!comm)
    {
    /*
     write multiple scattering SS spots to output
    */

        /* Sums of a spot of the substrate and one of the superstructure. Without a limit for the
           second there would be millions, and they would fill the whole picture. */
        const qreal most = MAX_SPOTS / domainList.count() / listGS.count();
        foreach (const Spot &spot, spotsInCircle(b[0], b[1], circleOf(most, cellGS / det, MAX_RADIUS)))
            foreach (const QPointF &gsSpot, listGS)
                if (!gsSpot.isNull() && !spot.position.isNull())
                {
                    listSS[i_dom].append(gsSpot + spot.position);
                    indicesSS[i_dom].append("");
                }
        }     /* if fabs .. */
    } /* for i_dom */


    QGraphicsScene *scene = new QGraphicsScene();
    ui->graphicsView->setRenderHint(QPainter::Antialiasing);
    QGraphicsScene *oldScene = ui->graphicsView->scene();
    ui->graphicsView->setScene(scene);
    delete oldScene;
    //ui->graphicsView->setSceneRect(-imax_1 * mag, -imax_2 * mag, imax_1*mag, imax_2*mag*2);

    qreal spotSize = 30;


    QtArrowItem arrow(0,0, true, 10, 10, true, 0, scene);
    arrow.show();

    QBrush brush = QBrush(QColor("blue"), Qt::NoBrush);
    QPen pen = QPen(brush, 10, Qt::SolidLine);
    pen.setColor(QColor("blue"));
    pen.setCapStyle(Qt::FlatCap);
    pen.setStyle(Qt::SolidLine);
    pen.setWidth(spotSize/8);
    pen.setJoinStyle(Qt::MiterJoin); //square
    //pen.setJoinStyle(Qt::RoundJoin); //square



    qreal rt2 = sqrt(2);
    //qreal width = spotSize/rt2; //square
    qreal width = spotSize * (sqrt(3)/2); //triangle

    QGraphicsItemGroup *indices =  new QGraphicsItemGroup;
    indices->setFlag(QGraphicsItem::ItemIsSelectable);
    QGraphicsItemGroup *spots = new QGraphicsItemGroup;
    spots->setFlag(QGraphicsItem::ItemIsSelectable);

    //Circle circle = Circle(spotSize);


    qreal pSize = spotSize;
    qreal pWidth = pSize / sqrt(2);
    qreal delta = pSize * (0.5 * sqrt(3));
    qreal quad = pSize * 0.5;

    QPainterPath path;
    path.moveTo(-quad, 2*quad);
    path.lineTo(quad, 2*quad);
    path.lineTo(quad, quad);
    path.lineTo(2*quad, quad);
    path.lineTo(2*quad, -quad);
    path.lineTo(quad, -quad);
    path.lineTo(quad, -2*quad);
    path.lineTo(-quad, -2*quad);
    path.lineTo(-quad, -quad);
    path.lineTo(-2*quad, -quad);
    path.lineTo(-2*quad, quad);
    path.lineTo(-quad, quad);
    path.closeSubpath();
    //path.lineTo(2*quad, quad);
    //path.lineTo(pWidth, 0);
    //path.lineTo(0, -pWidth);
    //path.closeSubpath(); //plus

    /* The y axis of the scene points down, the one of the pattern up. */
    int iSpot = 0;
    foreach(QPointF spot, listGS)
    {
        spot.setY(-spot.y());

        QPainterPath t = path;
        t.translate(spot);



        QGraphicsPathItem *p = scene->addPath(t, pen, brush);

        QGraphicsItem *c = scene->addRect(spot.x()-spotSize, spot.y()-spotSize, 2*spotSize, 2*spotSize);
        //p->setRotation(45);
        //p->translate(spot.x(), spot.y());

        //QGraphicsEllipseItem *circ = scene->addEllipse(spot.x(), spot.y(), 5, 5);
        QGraphicsTextItem *label = scene->addText(indicesGS[iSpot]);

        //circ->setPen(pen);
        //circ->setBrush(brush);

        label->setPos(spot.x()-spotSize/2 - spotSize*0, spot.y()+spotSize);
        label->setFlag(QGraphicsItem::ItemIsMovable);
        label->setFlag(QGraphicsItem::ItemIsSelectable);
        label->setDefaultTextColor(pen.color());

        ui->graphicsView->setAlignment(Qt::AlignLeft);
        label->setFont(QFont("Times", spotSize, 800));
        indices->addToGroup(label);

        //indices->hide();
        iSpot++;

    }

    spotSize /= 3;
    for(int i = 0; i < listSS.count(); i++)
    {
        for (int j = 0; j < listSS[i].count(); j++)
        {
            QPointF spot(listSS[i][j].x(), -listSS[i][j].y());
            QPainterPath t = path;
            t.translate(spot);

            QGraphicsEllipseItem *p = scene->addEllipse(spot.x()-spotSize, spot.y()-spotSize, spotSize*2, spotSize*2);

            if (indicesSS[i][j].isEmpty())
                continue;
            QGraphicsTextItem *label = scene->addText(indicesSS[i][j]);

            label->setPos(spot.x()-spotSize/2 - spotSize, spot.y()+spotSize);
            label->setFlag(QGraphicsItem::ItemIsMovable);
            label->setFlag(QGraphicsItem::ItemIsSelectable);
            label->setDefaultTextColor(pen.color());

        }
    }

    scene->addItem(indices);
    scene->addItem(spots);
    ui->graphicsView->setSceneRect(scene->itemsBoundingRect());
    ui->graphicsView->centerOn(0, 0);


//    PaintDialog *pd = new PaintDialog;
//    pd->show();

    QApplication::restoreOverrideCursor();
}

void MainWindow::wheelEvent(QWheelEvent* event)
{

    // Declare below as class member vars and set default values as below

    if (ui->actionZoom->isChecked())
    {    // Typical Calculations (Ref Qt Doc)
        const int degrees = event->angleDelta().y() / 8;
        int steps = degrees / 15;
        actionZoom(steps);
        return;
    }

    if (!ui->actionTranslate->isChecked() && event->type() == QEvent::GraphicsSceneWheel)
    {

    }


}
