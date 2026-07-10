#ifndef FACEEMBEDDER_H
#define FACEEMBEDDER_H

#include <opencv2/opencv.hpp>
#include <vector>

#include <opencv2/dnn.hpp>

class FaceEmbedder
{
public:
	FaceEmbedder();
	~FaceEmbedder();

	// 加载 ONNX 嵌入模型，返回是否成功
	bool loadOnnx(const std::string &path);

	// 计算输入人脸区域的特征向量
	// 输入为 BGR 图像（裁剪到人脸区域）
	std::vector<float> computeEmbedding(const cv::Mat &faceBgr);

private:
	int m_histBins;
	cv::dnn::Net m_net;
	bool m_netLoaded;
	cv::Size m_inputSize;
};

#endif // FACEEMBEDDER_H
