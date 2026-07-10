#ifndef REGISTRATIONDIALOG_H
#define REGISTRATIONDIALOG_H

#include <QDialog>
#include <QString>
#include <vector>

class QPushButton;
class QLineEdit;
class QLabel;

#include "persondatabase.h"
#include "facedetector.h"
#include "faceembedder.h"

class RegistrationDialog : public QDialog
{
	Q_OBJECT
public:
	// 传入已初始化的 detector/embedder（可为空）和数据库指针
	RegistrationDialog(FaceDetector *detector, FaceEmbedder *embedder, PersonDatabase *db, QWidget *parent=nullptr);

private slots:
	void onImportImages();
	void onAccept();

private:
	FaceDetector *m_detector;
	FaceEmbedder *m_embedder;
	PersonDatabase *m_db;

	QLineEdit *m_nameEdit;
	QLineEdit *m_deptEdit;
	QPushButton *m_importButton;
	QLabel *m_statusLabel;
};

#endif // REGISTRATIONDIALOG_H
