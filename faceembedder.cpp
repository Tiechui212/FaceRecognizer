#include "faceembedder.h"
#include <opencv2/imgproc.hpp>
#include <opencv2/dnn.hpp>
#include <iostream>
#include <QDebug>

FaceEmbedder::FaceEmbedder()
	: m_histBins(128), m_netLoaded(false), m_inputSize(112,112)
{
}

FaceEmbedder::~FaceEmbedder()
{
}

std::vector<float> FaceEmbedder::computeEmbedding(const cv::Mat &faceBgr)
{
	std::vector<float> embedding;
	if(faceBgr.empty()) return embedding;
	qDebug() << "computeEmbedding: input size=" << faceBgr.cols << "x" << faceBgr.rows << "channels=" << faceBgr.channels() << " m_netLoaded=" << m_netLoaded;

	if(m_netLoaded){
		// 使用 DNN 模型进行推理
		cv::Mat input;
		cv::Mat bgr;
		if(faceBgr.channels() == 3) bgr = faceBgr;
		else if(faceBgr.channels() == 4) cv::cvtColor(faceBgr, bgr, cv::COLOR_BGRA2BGR);
		else cv::cvtColor(faceBgr, bgr, cv::COLOR_GRAY2BGR);

		cv::Mat resized;
		cv::resize(bgr, resized, m_inputSize);
		qDebug() << "resized to" << m_inputSize.width << "x" << m_inputSize.height;
		// 一般 embedding 模型使用 RGB，归一化到 [0,1]
		cv::Mat rgb;
		cv::cvtColor(resized, rgb, cv::COLOR_BGR2RGB);
		cv::Mat blob = cv::dnn::blobFromImage(rgb, 1.0/255.0, m_inputSize, cv::Scalar(0,0,0), true, false);
		qDebug() << "blob total=" << blob.total() << "dims=" << blob.dims;
		m_net.setInput(blob);
		cv::Mat out = m_net.forward();
		qDebug() << "net forward: out.empty=" << out.empty() << " dims=" << out.dims << " total=" << out.total() << " type=" << out.type();
		// 输出可能为 1xN 或 Nx1
		cv::Mat flat = out.reshape(1, 1);
		qDebug() << "flat cols=" << flat.cols << " rows=" << flat.rows;
		embedding.resize(flat.cols);
		if(flat.type() != CV_32F){
			qDebug() << "Warning: output type is not CV_32F, type=" << flat.type();
		}
		int showN = std::min(flat.cols, 5);
		for(int i=0;i<flat.cols;i++){
			float v = 0.0f;
			if(flat.type() == CV_32F) v = flat.at<float>(0,i);
			else if(flat.type() == CV_64F) v = static_cast<float>(flat.at<double>(0,i));
			embedding[i] = v;
			if(i < showN) qDebug() << "out[" << i << "]=" << v;
		}

		// L2 归一化
		double norm = 0.0;
		for(float v : embedding) norm += v*v;
		norm = std::sqrt(norm) + 1e-12;
		for(float &v : embedding) v = static_cast<float>(v / norm);
		return embedding;
	}

	// 回退到直方图占位实现
	cv::Mat hsv;
	if(faceBgr.channels() == 3)
		cv::cvtColor(faceBgr, hsv, cv::COLOR_BGR2HSV);
	else if(faceBgr.channels() == 4){
		cv::Mat bgr;
		cv::cvtColor(faceBgr, bgr, cv::COLOR_BGRA2BGR);
		cv::cvtColor(bgr, hsv, cv::COLOR_BGR2HSV);
	} else {
		cv::Mat bgr;
		cv::cvtColor(faceBgr, bgr, cv::COLOR_GRAY2BGR);
		cv::cvtColor(bgr, hsv, cv::COLOR_BGR2HSV);
	}

	// 使用 H 通道直方图作为简单 embedding
	std::vector<cv::Mat> channels;
	cv::split(hsv, channels);
	cv::Mat hist;
	int histSize = m_histBins;
	float range[] = {0, 180};
	const float* histRange = { range };
	cv::calcHist(&channels[0], 1, 0, cv::Mat(), hist, 1, &histSize, &histRange);
	if(cv::sum(hist)[0] != 0)
		hist /= static_cast<float>(faceBgr.rows * faceBgr.cols);

	embedding.resize(histSize);
	for(int i=0;i<histSize;i++) embedding[i] = hist.at<float>(i);

	double norm = 0.0;
	for(float v : embedding) norm += v*v;
	norm = std::sqrt(norm) + 1e-12;
	for(float &v : embedding) v = static_cast<float>(v / norm);

	return embedding;
}

bool FaceEmbedder::loadOnnx(const std::string &path)
{
	try{
		m_net = cv::dnn::readNet(path);
		// 强制使用 CPU 后端以保证兼容性
		try{
			m_net.setPreferableBackend(cv::dnn::DNN_BACKEND_DEFAULT);
			m_net.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);
		}catch(const cv::Exception &e){
			std::cerr << "Failed to set DNN backend/target to CPU for embedder: " << e.what() << std::endl;
		}
		m_netLoaded = true;
		// 尝试推断输入大小（若无法确定，保留默认）
		// OpenCV 不直接提供输入尺寸查询，这里保留默认 112x112
	}catch(const cv::Exception &e){
		std::cerr << "Failed to load embedding ONNX: " << e.what() << std::endl;
		m_netLoaded = false;
	}
	return m_netLoaded;
}
