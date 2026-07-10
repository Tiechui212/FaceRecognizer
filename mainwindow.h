#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

#include "facedetector.h"
#include "faceembedder.h"
#include "persondatabase.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class VideoCaptureThread;
class QLabel;
class QPushButton;
class QImage;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow *ui;
    class VideoCaptureThread *m_captureThread;
    QLabel *m_videoLabel;
    QPushButton *m_startButton;
    QPushButton *m_stopButton;
    QPushButton *m_loadButton;
    QPushButton *m_setDetectButton;
    QPushButton *m_setEmbedButton;
    QPushButton *m_registerButton;

    // 可配置的模型路径
    QString m_detectModelPath;
    QString m_embedModelPath;

    // 本窗口持有的检测与嵌入器实例
    FaceDetector m_detector;
    FaceEmbedder m_embedder;
    bool m_modelsInitialized = false;
    // 数据库
    PersonDatabase m_db;

private slots:
    void onStartClicked();
    void onStopClicked();
    void onFrameReady(const QImage &image);
    void onLoadImageClicked();
    void onSetDetectModelClicked();
    void onSetEmbedModelClicked();
};
#endif // MAINWINDOW_H
