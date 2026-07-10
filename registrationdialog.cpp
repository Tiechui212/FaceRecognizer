#include "registrationdialog.h"
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QDebug>

#include <opencv2/imgcodecs.hpp>

RegistrationDialog::RegistrationDialog(FaceDetector *detector, FaceEmbedder *embedder, PersonDatabase *db, QWidget *parent)
	: QDialog(parent), m_detector(detector), m_embedder(embedder), m_db(db)
{
	setWindowTitle(tr("Register Person"));
	QVBoxLayout *v = new QVBoxLayout(this);
	m_nameEdit = new QLineEdit(this);
	m_nameEdit->setPlaceholderText(tr("Name"));
	m_deptEdit = new QLineEdit(this);
	m_deptEdit->setPlaceholderText(tr("Department"));
	v->addWidget(m_nameEdit);
	v->addWidget(m_deptEdit);

	m_importButton = new QPushButton(tr("Import Images and Register"), this);
	connect(m_importButton, &QPushButton::clicked, this, &RegistrationDialog::onImportImages);
	v->addWidget(m_importButton);

	m_statusLabel = new QLabel(this);
	v->addWidget(m_statusLabel);

	QHBoxLayout *hl = new QHBoxLayout();
	QPushButton *ok = new QPushButton(tr("Close"), this);
	connect(ok, &QPushButton::clicked, this, &RegistrationDialog::accept);
	hl->addStretch();
	hl->addWidget(ok);
	v->addLayout(hl);
}

void RegistrationDialog::onImportImages()
{
	QStringList files = QFileDialog::getOpenFileNames(this, tr("Select Images"), QString(), tr("Images (*.png *.jpg *.jpeg *.bmp)"));
	if(files.isEmpty()) return;
	QString name = m_nameEdit->text().trimmed();
	if(name.isEmpty()){
		QMessageBox::warning(this, tr("Input"), tr("Please enter a name."));
		return;
	}
	QString dept = m_deptEdit->text().trimmed();
	int personId = m_db->addPerson(name, dept);
	if(personId < 0){
		QMessageBox::critical(this, tr("DB"), tr("Failed to create person in database."));
		return;
	}

	int stored = 0;
	for(const QString &f : files){
		cv::Mat img = cv::imread(f.toStdString());
		if(img.empty()){
			qWarning() << "Failed to read image" << f;
			continue;
		}
		std::vector<cv::Rect> faces;
		if(m_detector) faces = m_detector->detect(img);
		else {
			// no detector provided, try default cascade via temporary FaceDetector
			FaceDetector tmp;
			faces = tmp.detect(img);
		}
		if(faces.empty()){
			qWarning() << "No face detected in" << f;
			continue;
		}
		// use first face
		cv::Mat face = img(faces[0]).clone();
		std::vector<float> emb;
		if(m_embedder) emb = m_embedder->computeEmbedding(face);
		else {
			FaceEmbedder tmp;
			emb = tmp.computeEmbedding(face);
		}
		if(emb.empty()){
			qWarning() << "Embedding empty for" << f;
			continue;
		}
		if(m_db->addEmbedding(personId, emb)) stored++;
	}

	m_statusLabel->setText(tr("Stored %1 embeddings").arg(stored));
	QMessageBox::information(this, tr("Done"), tr("Registered %1 embeddings for %2").arg(stored).arg(name));
}

void RegistrationDialog::onAccept()
{
	accept();
}

