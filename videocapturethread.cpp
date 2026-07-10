#include "videocapturethread.h"
#include <QImage>
#include <QDebug>

VideoCaptureThread::VideoCaptureThread(int cameraIndex, QObject *parent)
	: QThread(parent), m_cameraIndex(cameraIndex), m_running(false)
{
}

VideoCaptureThread::~VideoCaptureThread()
{
	stop();
	wait();
}

void VideoCaptureThread::stop()
{
	m_running.store(false);
}

static QImage matToQImage(const cv::Mat &mat)
{
	if(mat.empty()) return QImage();
	cv::Mat rgb;
	if(mat.channels() == 3)
		cv::cvtColor(mat, rgb, cv::COLOR_BGR2RGB);
	else if(mat.channels() == 4)
		cv::cvtColor(mat, rgb, cv::COLOR_BGRA2RGBA);
	else
		cv::cvtColor(mat, rgb, cv::COLOR_GRAY2RGB);

	return QImage(rgb.data, rgb.cols, rgb.rows, static_cast<int>(rgb.step), QImage::Format_RGB888).copy();
}

void VideoCaptureThread::run()
{
	cv::VideoCapture cap;
	cap.open(m_cameraIndex);
	if(!cap.isOpened()){
		qWarning() << "Failed to open camera index" << m_cameraIndex;
		return;
	}

	m_running.store(true);
	cv::Mat frame;
	while(m_running.load()){
		if(!cap.read(frame)){
			msleep(10);
			continue;
		}
		QImage img = matToQImage(frame);
		if(!img.isNull()) emit frameReady(img);
		msleep(30); // ~33 FPS cap
	}
	cap.release();
}
