// An application that does not close when it is asked, for scripts/desktop.sh:
//   stubbornapp <asks|ignores|freezes> <title>
#include <QApplication>
#include <QCloseEvent>
#include <QLabel>
#include <QMessageBox>
#include <QThread>
#include <QTimer>

class Stubborn : public QLabel
{
public:
    explicit Stubborn(const QString &how)
        : QLabel(how)
        , m_how(how)
    {
        setAlignment(Qt::AlignCenter);
        resize(500, 320);
        if (how == QLatin1StringView("freezes")) {
            QTimer::singleShot(std::chrono::seconds(2), this, [] {
                QThread::sleep(std::chrono::minutes(10));
            });
        }
    }

protected:
    void closeEvent(QCloseEvent *event) override
    {
        event->ignore();
        if (m_how == QLatin1StringView("asks") && !m_asking) {
            m_asking = true;
            const auto answer = QMessageBox::question(this, windowTitle(), QStringLiteral("Save it before closing?"), QMessageBox::Save | QMessageBox::Cancel);
            m_asking = false;
            event->setAccepted(answer == QMessageBox::Save);
        }
    }

private:
    const QString m_how;
    bool m_asking = false;
};

int main(int argc, char **argv)
{
    QCoreApplication::setAttribute(Qt::AA_DisableSessionManager);
    QApplication app(argc, argv);
    app.setDesktopFileName(QStringLiteral("stubborn-") + app.arguments().value(1));
    Stubborn window(app.arguments().value(1));
    window.setWindowTitle(app.arguments().value(2));
    window.show();
    return app.exec();
}
