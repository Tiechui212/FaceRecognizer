#ifndef VIDEOCAPTURETHREAD_H
#define VIDEOCAPTURETHREAD_H

#include <QThread>
#include <QImage>
#include <atomic>
#include <opencv2/opencv.hpp>

class VideoCaptureThread : public QThread
{
	Q_OBJECT
public:
	explicit VideoCaptureThread(int cameraIndex = 0, QObject *parent = nullptr);
	~VideoCaptureThread();
	void stop();
signals:
	void frameReady(const QImage &image);
protected:
	void run() override;
private:
	int m_cameraIndex;
	std::atomic<bool> m_running;
};

#endif // VIDEOCAPTURETHREAD_H
