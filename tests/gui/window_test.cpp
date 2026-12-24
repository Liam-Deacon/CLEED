/* Test of a graphical program without a screen.
 *
 * This library is loaded together with the program (LD_PRELOAD on Linux,
 * DYLD_INSERT_LIBRARIES on macOS). After the start of the program it fills in fields, calls a
 * function of the main window, prints what is in the windows, and quits.
 *
 *   GUI_TEST_SET       fields and their contents: "lineOutput=ni.xyz|dblspin_h=1" (optional)
 *   GUI_TEST_CALL      functions of the main window: "loadFile a.patt|savePicture a.png" (optional)
 *   GUI_TEST_LABEL     text which is counted in the drawing (optional)
 *   GUI_TEST_PICTURE   beginning of the names of pictures of the windows (optional)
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
    else
        fail("no field " + name);
}

static void call(const QString &command)
{
    const QByteArray name = command.section(' ', 0, 0).toUtf8();
    const QString value = command.section(' ', 1);
    if (!(value.isEmpty() ? QMetaObject::invokeMethod(main_window(), name.constData())
                          : QMetaObject::invokeMethod(main_window(), name.constData(), Q_ARG(QString, value))))
        fail("no function " + command);
}

static void inspect()
{
    const QString label = qEnvironmentVariable("GUI_TEST_LABEL");
    const QString picture = qEnvironmentVariable("GUI_TEST_PICTURE");
    int number = 0;

    for (const QString &setting : qEnvironmentVariable("GUI_TEST_SET").split('|', Qt::SkipEmptyParts))
        set_field(setting);
    for (const QString &command : qEnvironmentVariable("GUI_TEST_CALL").split('|', Qt::SkipEmptyParts))
        call(command);

    for (QWidget *window : windows()) {
        long long items = 0, labels = 0;
        for (QGraphicsView *view : window->findChildren<QGraphicsView *>())
            for (QGraphicsItem *item : view->scene() ? view->scene()->items() : QList<QGraphicsItem *>()) {
                const auto *text = qgraphicsitem_cast<QGraphicsTextItem *>(item);
                ++items;
                if (text && text->toPlainText() == label)
                    ++labels;
            }
        const QStatusBar *status = window->findChild<QStatusBar *>();
        std::printf("window '%s', %lld items, %lld labels '%s', status '%s'\n",
                    qPrintable(window->windowTitle()), items, labels, qPrintable(label),
                    status ? qPrintable(status->currentMessage()) : "");
        if (!picture.isEmpty())
            window->grab().save(QString("%1_%2.png").arg(picture).arg(number++));
    }
    std::fflush(stdout);
    QCoreApplication::exit(0);
}

/* Print a message of the program and confirm it. */
static void read_message()
{
    if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
        std::printf("message '%s' '%s'\n", qPrintable(box->text()), qPrintable(box->informativeText()));
        box->done(QMessageBox::Ok);
    } else if (QApplication::activeModalWidget()) {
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
    QObject::connect(messages, &QTimer::timeout, app, read_message);
    messages->start(200);
    QTimer::singleShot(500, app, inspect);
    QTimer::singleShot(30000, app, [] { fail("the program does not end"); });
}
Q_COREAPP_STARTUP_FUNCTION(start)
