#ifndef FACEDETECTOR_H
#define FACEDETECTOR_H

#include <opencv2/opencv.hpp>
#include <vector>

#include <opencv2/dnn.hpp>

class FaceDetector
{
public:
	FaceDetector();
	~FaceDetector();

	// 尝试加载级联模型文件，返回是否成功
	bool loadCascade(const std::string &path);
	// 加载基于 ONNX 的检测模型（例如 YuNet），返回是否成功
	bool loadOnnx(const std::string &path);

	// 在输入 BGR 图像中检测人脸，返回矩形列表
	std::vector<cv::Rect> detect(const cv::Mat &bgrImage, double scaleFactor = 1.1, int minNeighbors = 3);

	bool isLoaded() const { return m_loaded; }

private:
	cv::CascadeClassifier m_cascade;
	bool m_loaded;
	cv::dnn::Net m_net;
	bool m_netLoaded;
};

#endif // FACEDETECTOR_H
