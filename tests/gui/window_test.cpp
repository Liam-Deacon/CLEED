/* Test of a graphical program without a screen.
 *
 * This library is loaded together with the program (LD_PRELOAD on Linux,
 * DYLD_INSERT_LIBRARIES on macOS). After the start of the program it fills in fields, uses the
 * window, prints what is in the windows, and quits.
 *
 *   GUI_TEST_SET       fields and their contents: "lineOutput=ni.xyz|dblspin_h=1" (optional)
 *   GUI_TEST_CALL      steps separated by "|" (optional):
 *                        click <button or action>
 *                        picture <file>      is it complete, and is there a drawing? Then remove it.
 *                        clipboard           is there a drawing?
 *                        setting <key>       from the settings of the program
 *                        <function of the main window> [text], for example loadFile a.patt
 *   GUI_TEST_FILE      file which is chosen in a dialog (optional)
 *   GUI_TEST_LABEL     text which is counted in the drawing (optional)
 *   GUI_TEST_SPOT      position "x,y" in the drawing whose circles are counted (optional)
 *   GUI_TEST_PICTURE   beginning of the names of pictures of the windows, for the documentation
 *
 * The settings of the user are neither read nor changed.
 */
#include <QtWidgets>
#include <cstdio>

static void fail(const QString &reason)
{
    std::printf("test failed: %s\n", qPrintable(reason));
    std::fflush(stdout);
    std::_Exit(3);
}

static QList<QWidget *> windows()
{
    QList<QWidget *> visible;
    for (QWidget *window : QApplication::topLevelWidgets())
        if (window->isVisible())
            visible.append(window);
    return visible;
}

static QMainWindow *main_window()
{
    for (QWidget *window : windows())
        if (auto *main = qobject_cast<QMainWindow *>(window))
            return main;
    fail("no main window");
    return nullptr;
}

static void set_field(const QString &setting)
{
    const QString name = setting.section('=', 0, 0), value = setting.section('=', 1);
    QMainWindow *window = main_window();
    if (auto *line = window->findChild<QLineEdit *>(name))
        line->setText(value);
    else if (auto *number = window->findChild<QDoubleSpinBox *>(name))
        number->setValue(value.toDouble());
    else if (auto *box = window->findChild<QCheckBox *>(name))
        box->setChecked(value == "on");
    else if (auto *list = window->findChild<QComboBox *>(name))
        list->setCurrentText(value);
    else
        fail("no field " + name);
}

static void print_picture(const QString &name, const QImage &picture)
{
    QSet<QRgb> colours;
    for (int y = 0; y < picture.height(); ++y)
        for (int x = 0; x < picture.width(); ++x)
            colours.insert(picture.pixel(x, y));
    std::printf("%s: %d x %d with %s\n", qPrintable(name), picture.width(), picture.height(),
                colours.size() > 1 ? "a drawing" : "nothing");
}

static void print_file(const QString &name)
{
    QFile file(name);
    if (!file.open(QIODevice::ReadOnly))
        fail("cannot read " + name);
    const QByteArray data = file.readAll();
    file.remove();                                      // the next test must write it again
    if (name.endsWith(".svg")) {
        QXmlStreamReader xml(data);
        int shapes = 0;
        while (!xml.atEnd())
            if (xml.readNext() == QXmlStreamReader::StartElement && (xml.name() == u"path" || xml.name() == u"text"))
                ++shapes;
        std::printf("%s: %s with %s\n", qPrintable(name), xml.hasError() ? "incomplete" : "complete",
                    shapes > 10 ? "a drawing" : "nothing");
    } else if (name.endsWith(".pdf")) {
        std::printf("%s: %s with %s\n", qPrintable(name),
                    data.startsWith("%PDF") && data.trimmed().endsWith("%%EOF") ? "complete" : "incomplete",
                    data.size() > 5000 ? "a drawing" : "nothing");
    } else {
        print_picture(name, QImage::fromData(data));
    }
}

static void step(const QString &command)
{
    const QString name = command.section(' ', 0, 0), value = command.section(' ', 1);
    QMainWindow *window = main_window();
    if (name == "click") {
        if (auto *button = window->findChild<QAbstractButton *>(value))
            button->click();
        else if (auto *action = window->findChild<QAction *>(value))
            action->trigger();
        else
            fail("no button " + value);
    } else if (name == "set") {
        set_field(value);
    } else if (name == "impatient") {                   // press the button again, then close the window
        auto *button = window->findChild<QAbstractButton *>(value);
        QTimer::singleShot(500, button, SLOT(click()));
        QTimer::singleShot(700, window, SLOT(close()));
    } else if (name == "picture") {
        print_file(value);
    } else if (name == "clipboard") {
        print_picture("clipboard", QGuiApplication::clipboard()->image());
    } else if (name == "setting") {
        std::printf("setting %s '%s'\n", qPrintable(value), qPrintable(QSettings().value(value).toString()));
    } else if (!(value.isEmpty() ? QMetaObject::invokeMethod(window, name.toUtf8().constData())
                                 : QMetaObject::invokeMethod(window, name.toUtf8().constData(), Q_ARG(QString, value)))) {
        fail("no function " + command);
    }
}

static void inspect()
{
    const QString label = qEnvironmentVariable("GUI_TEST_LABEL");
    const QStringList spot = qEnvironmentVariable("GUI_TEST_SPOT", "0,0").split(',');
    const QString picture = qEnvironmentVariable("GUI_TEST_PICTURE");
    int number = 0;

    for (const QString &setting : qEnvironmentVariable("GUI_TEST_SET").split('|', Qt::SkipEmptyParts))
        set_field(setting);
    for (const QString &command : qEnvironmentVariable("GUI_TEST_CALL").split('|', Qt::SkipEmptyParts))
        step(command);

    for (QWidget *window : windows()) {
        long long items = 0;
        int labels = 0, circles = 0;
        QString places;
        for (QGraphicsView *view : window->findChildren<QGraphicsView *>())
            for (QGraphicsItem *item : view->scene() ? view->scene()->items() : QList<QGraphicsItem *>()) {
                const auto *text = qgraphicsitem_cast<QGraphicsTextItem *>(item);
                ++items;
                if (qgraphicsitem_cast<QGraphicsEllipseItem *>(item)
                    && QLineF(item->sceneBoundingRect().center(), QPointF(spot[0].toDouble(), spot[1].toDouble())).length() < 1)
                    ++circles;
                if (text && text->toPlainText() == label) {
                    ++labels;
                    places += QString(" at %1 %2").arg(text->x() < 0 ? "left" : "right", text->y() < 0 ? "top" : "bottom");
                }
            }
        QString status;
        if (const QStatusBar *bar = window->findChild<QStatusBar *>()) {
            status = bar->currentMessage();
            for (const QLabel *text : bar->findChildren<QLabel *>())
                status += text->text() + (text->width() < text->sizeHint().width() ? " (cut off)" : "");
        }
        std::printf("window '%s', %lld items, %d labels '%s'%s, status '%s', %d circles\n",
                    qPrintable(window->windowTitle()), items, labels, qPrintable(label), qPrintable(places),
                    qPrintable(status), circles);
        if (!picture.isEmpty())
            window->grab().save(QString("%1_%2.png").arg(picture).arg(number++));
    }
    std::fflush(stdout);
    QCoreApplication::exit(0);
}

/* Print a message of the program and confirm it, or choose a file. */
static void answer()
{
    QWidget *window = QApplication::activeModalWidget();
    if (auto *box = qobject_cast<QMessageBox *>(window)) {
        std::printf("message '%s' '%s'\n", qPrintable(box->text()), qPrintable(box->informativeText()));
        QAbstractButton *yes = box->button(QMessageBox::Yes);
        (yes ? yes : box->button(QMessageBox::Ok))->click();
    } else if (auto *dialog = qobject_cast<QFileDialog *>(window); dialog && qEnvironmentVariableIsSet("GUI_TEST_FILE")) {
        dialog->findChild<QLineEdit *>()->setText(qEnvironmentVariable("GUI_TEST_FILE"));
        // later, because the timer of this function does not work while the dialog asks a question
        QMetaObject::invokeMethod(dialog, "accept", Qt::QueuedConnection);
    } else if (window) {
        fail("the program waits for a choice");
    }
}

static void start()
{
    static QTemporaryDir settings;
    QCoreApplication *app = QCoreApplication::instance();
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());

    auto *messages = new QTimer(app);
    QObject::connect(messages, &QTimer::timeout, app, answer);
    messages->start(200);
    QTimer::singleShot(500, app, inspect);
    QTimer::singleShot(50000, app, [] { fail("the program does not end"); });
}
Q_COREAPP_STARTUP_FUNCTION(start)
