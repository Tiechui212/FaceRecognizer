#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "videocapturethread.h"
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPixmap>
#include <QFileDialog>
#include <QDebug>
#include <QImage>
#include "facedetector.h"
#include "faceembedder.h"
#include "registrationdialog.h"
#include "persondatabase.h"
#include <opencv2/opencv.hpp>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_captureThread(nullptr)
    , m_videoLabel(nullptr)
    , m_startButton(nullptr)
    , m_stopButton(nullptr)
{
    ui->setupUi(this);

    // 在现有 centralWidget 上动态添加布局和控件
    QWidget *central = ui->centralwidget;
    QVBoxLayout *vlay = new QVBoxLayout(central);

    m_videoLabel = new QLabel(tr("Video Display"), central);
    m_videoLabel->setMinimumSize(640, 360);
    m_videoLabel->setAlignment(Qt::AlignCenter);
    vlay->addWidget(m_videoLabel);

    QHBoxLayout *hlay = new QHBoxLayout();
    m_startButton = new QPushButton(tr("Start"), central);
    m_stopButton = new QPushButton(tr("Stop"), central);
    m_loadButton = new QPushButton(tr("Load Image"), central);
    m_setDetectButton = new QPushButton(tr("Set Detect Model"), central);
    m_setEmbedButton = new QPushButton(tr("Set Embed Model"), central);
    m_registerButton = new QPushButton(tr("Register Person"), central);
    hlay->addWidget(m_startButton);
    hlay->addWidget(m_stopButton);
    hlay->addWidget(m_loadButton);
    hlay->addWidget(m_setDetectButton);
    hlay->addWidget(m_setEmbedButton);
    hlay->addWidget(m_registerButton);
    vlay->addLayout(hlay);
    connect(m_startButton, &QPushButton::clicked, this, &MainWindow::onStartClicked);
    connect(m_stopButton, &QPushButton::clicked, this, &MainWindow::onStopClicked);
    connect(m_loadButton, &QPushButton::clicked, this, &MainWindow::onLoadImageClicked);
    connect(m_setDetectButton, &QPushButton::clicked, this, &MainWindow::onSetDetectModelClicked);
    connect(m_setEmbedButton, &QPushButton::clicked, this, &MainWindow::onSetEmbedModelClicked);
    connect(m_registerButton, &QPushButton::clicked, this, [this](){
        // 延迟包含以避免头循环
        RegistrationDialog dlg(&m_detector, &m_embedder, &m_db, this);
        dlg.exec();
    });

    // 打开或创建默认数据库文件
    m_db.open("facerec.db");
}

MainWindow::~MainWindow()
{
    if(m_captureThread){
        m_captureThread->stop();
        m_captureThread->wait();
        delete m_captureThread;
        m_captureThread = nullptr;
    }
    delete ui;
}

void MainWindow::onStartClicked()
{
    if(m_captureThread) return; // 已经在运行
    m_captureThread = new VideoCaptureThread(0, this);
    connect(m_captureThread, &VideoCaptureThread::frameReady, this, &MainWindow::onFrameReady);
    m_captureThread->start();
}

void MainWindow::onStopClicked()
{
    if(!m_captureThread) return;
    m_captureThread->stop();
    m_captureThread->wait();
    delete m_captureThread;
    m_captureThread = nullptr;
}

void MainWindow::onFrameReady(const QImage &image)
{
    if(image.isNull()) return;
    // 将 QImage 转为 cv::Mat 以便检测与特征提取
    QImage img32 = image.convertToFormat(QImage::Format_RGB888);
    cv::Mat mat(img32.height(), img32.width(), CV_8UC3, const_cast<uchar*>(img32.bits()), img32.bytesPerLine());
    cv::Mat bgr;
    cv::cvtColor(mat, bgr, cv::COLOR_RGB2BGR);
    // 首次到帧时根据用户配置加载模型（若提供）
    if(!m_modelsInitialized){
        m_modelsInitialized = true;
        if(!m_detectModelPath.isEmpty()){
            bool ok = m_detector.loadOnnx(m_detectModelPath.toStdString());
            if(!ok) qWarning("Failed to load detect model: %s", m_detectModelPath.toLocal8Bit().constData());
        }
        if(!m_embedModelPath.isEmpty()){
            bool ok = m_embedder.loadOnnx(m_embedModelPath.toStdString());
            if(!ok) qWarning("Failed to load embed model: %s", m_embedModelPath.toLocal8Bit().constData());
        }
    }

    cv::Mat disp = bgr.clone();
    auto faces = m_detector.detect(bgr);
    int idx = 0;
    for(const auto &r : faces){
        cv::rectangle(disp, r, cv::Scalar(0,255,0), 2);
        cv::Mat face = bgr(r).clone();
        auto emb = m_embedder.computeEmbedding(face);
        // 在人脸上显示 embedding 向量范数（占位信息）
        double norm = 0.0;
        for(float v : emb) norm += v*v;
        norm = std::sqrt(norm);
        std::string label = "face" + std::to_string(idx) + " n=" + std::to_string((int)(norm*1000));
        cv::putText(disp, label, cv::Point(r.x, r.y-5), cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0,255,0), 1);
        idx++;
    }

    // 转回 QImage 显示
    cv::Mat rgb;
    cv::cvtColor(disp, rgb, cv::COLOR_BGR2RGB);
    QImage outImg(rgb.data, rgb.cols, rgb.rows, static_cast<int>(rgb.step), QImage::Format_RGB888);
    QPixmap pix = QPixmap::fromImage(outImg.copy()).scaled(m_videoLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    m_videoLabel->setPixmap(pix);
}

void MainWindow::onLoadImageClicked()
{
    QString file = QFileDialog::getOpenFileName(this, tr("Open Image"), QString(), tr("Images (*.png *.jpg *.jpeg *.bmp)"));
    if(file.isEmpty()) return;

    // 如果摄像头线程在运行，先停止它
    if(m_captureThread){
        m_captureThread->stop();
        m_captureThread->wait();
        delete m_captureThread;
        m_captureThread = nullptr;
    }

    QImage img;
    if(!img.load(file)) return;
    onFrameReady(img);
}

void MainWindow::onSetDetectModelClicked()
{
    QString file = QFileDialog::getOpenFileName(this, tr("Select Detect ONNX Model"), QString(), tr("ONNX Files (*.onnx);;All Files (*)"));
    if(file.isEmpty()) return;
    m_detectModelPath = file;
    bool ok = m_detector.loadOnnx(m_detectModelPath.toStdString());
    if(ok) {
        qDebug() << "模型加载成功: 检测模型 ->" << m_detectModelPath;
    } else {
        qDebug() << "模型加载失败: 检测模型 ->" << m_detectModelPath;
        qWarning("Failed to load detect model immediately: %s", m_detectModelPath.toLocal8Bit().constData());
    }
}

void MainWindow::onSetEmbedModelClicked()
{
    QString file = QFileDialog::getOpenFileName(this, tr("Select Embed ONNX Model"), QString(), tr("ONNX Files (*.onnx);;All Files (*)"));
    if(file.isEmpty()) return;
    m_embedModelPath = file;
    bool ok = m_embedder.loadOnnx(m_embedModelPath.toStdString());
    if(ok) {
        qDebug() << "模型加载成功: embedding 模型 ->" << m_embedModelPath;
    } else {
        qDebug() << "模型加载失败: embedding 模型 ->" << m_embedModelPath;
        qWarning("Failed to load embed model immediately: %s", m_embedModelPath.toLocal8Bit().constData());
    }
}

