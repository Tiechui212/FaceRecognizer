#include "facedetector.h"
#include <opencv2/imgproc.hpp>
#include <opencv2/objdetect.hpp>
#include <iostream>

#include <opencv2/dnn.hpp>

FaceDetector::FaceDetector()
	: m_loaded(false), m_netLoaded(false)
{
	// 尝试在常见位置加载 Haar Cascade
	const std::vector<std::string> candidates = {
		"./models/haarcascade_frontalface_default.xml",
		"haarcascade_frontalface_default.xml",
		"./haarcascade_frontalface_default.xml"
	};
	for(const auto &p : candidates){
		if(m_cascade.load(p)){
			m_loaded = true;
			break;
		}
	}
}

FaceDetector::~FaceDetector()
{
}

bool FaceDetector::loadCascade(const std::string &path)
{
	m_loaded = m_cascade.load(path);
	return m_loaded;
}

bool FaceDetector::loadOnnx(const std::string &path)
{
	try{
		m_net = cv::dnn::readNet(path);
		// 强制使用 CPU 后端以保证兼容性
		try{
			m_net.setPreferableBackend(cv::dnn::DNN_BACKEND_DEFAULT);
			m_net.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);
		}catch(const cv::Exception &e){
			std::cerr << "Failed to set DNN backend/target to CPU: " << e.what() << std::endl;
		}
		m_netLoaded = true;
	}catch(const cv::Exception &e){
		std::cerr << "Failed to load ONNX model: " << e.what() << std::endl;
		m_netLoaded = false;
	}
	return m_netLoaded;
}

std::vector<cv::Rect> FaceDetector::detect(const cv::Mat &bgrImage, double scaleFactor, int minNeighbors)
{
	std::vector<cv::Rect> faces;
	if(bgrImage.empty()) return faces;

	if(m_netLoaded){
		// 使用 DNN 模型检测，假设输出为标准 SSD 风格 [1,1,N,7] 或 [N,6]
		cv::Mat blob = cv::dnn::blobFromImage(bgrImage, 1.0/255.0, cv::Size(320,320), cv::Scalar(), true, false);
		m_net.setInput(blob);
		cv::Mat out = m_net.forward();

		// 解析多种可能的输出格式
		if(out.dims == 4 && out.size[2] > 0 && out.size[3] == 7){
			// [1,1,N,7]
			const float *data = (float*)out.data;
			int num = out.size[2];
			int step = out.size[3];
			for(int i=0;i<num;i++){0x00007FF902A4A80A 处(位于 FaceRecognizer.exe 中)有未经处理的异常: Microsoft C++ 异常: cv::Exception，位于内存位置 0x000000F35FD4F320 处。
				float image_id = data[i*step + 0];
				float label = data[i*step + 1];
				float score = data[i*step + 2];
				float x1 = data[i*step + 3] * bgrImage.cols;
				float y1 = data[i*step + 4] * bgrImage.rows;
				float x2 = data[i*step + 5] * bgrImage.cols;
				float y2 = data[i*step + 6] * bgrImage.rows;
				if(score > 0.5){
					cv::Rect r(cv::Point((int)x1, (int)y1), cv::Point((int)x2, (int)y2));
					faces.push_back(r & cv::Rect(0,0,bgrImage.cols,bgrImage.rows));
				}
			}
			return faces;
		}

		// 另一种常见格式： [N,6] 每行 [x, y, w, h, score, ?]
		if(out.dims == 2 && out.cols >= 6){
			for(int i=0;i<out.rows;i++){
				float x = out.at<float>(i,0);
				float y = out.at<float>(i,1);
				float w = out.at<float>(i,2);
				float h = out.at<float>(i,3);
				float score = out.at<float>(i,4);
				if(score > 0.5){
					int x1 = static_cast<int>(x);
					int y1 = static_cast<int>(y);
					int x2 = static_cast<int>(x + w);
					int y2 = static_cast<int>(y + h);
					faces.emplace_back(x1,y1,x2-x1,y2-y1);
				}
			}
			return faces;
		}

		// 无法解析，回退
	}

	// 如果未加载 DNN，回退到 Cascade
	if(!m_loaded) return faces;

	cv::Mat gray;
	if(bgrImage.channels() == 3)
		cv::cvtColor(bgrImage, gray, cv::COLOR_BGR2GRAY);
	else if(bgrImage.channels() == 4)
		cv::cvtColor(bgrImage, gray, cv::COLOR_BGRA2GRAY);
	else
		gray = bgrImage;

	cv::equalizeHist(gray, gray);
	m_cascade.detectMultiScale(gray, faces, scaleFactor, minNeighbors, 0|cv::CASCADE_SCALE_IMAGE, cv::Size(30,30));
	return faces;
}
