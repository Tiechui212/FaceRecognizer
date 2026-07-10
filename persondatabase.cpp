#include "persondatabase.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>

PersonDatabase::PersonDatabase()
{
}

PersonDatabase::~PersonDatabase()
{
	if(m_db.isOpen()) m_db.close();
}

bool PersonDatabase::open(const QString &path)
{
	if(QSqlDatabase::contains("facerec_db")){
		m_db = QSqlDatabase::database("facerec_db");
	} else {
		m_db = QSqlDatabase::addDatabase("QSQLITE", "facerec_db");
	}
	m_db.setDatabaseName(path);
	if(!m_db.open()){
		qWarning() << "Failed to open database:" << m_db.lastError().text();
		return false;
	}
	return createTables();
}

bool PersonDatabase::createTables()
{
	QSqlQuery q(m_db);
	// persons 表
	if(!q.exec(
		"CREATE TABLE IF NOT EXISTS persons ("
		"id INTEGER PRIMARY KEY AUTOINCREMENT,"
		"name TEXT NOT NULL,"
		"department TEXT"
		")"
	)){
		qWarning() << "Create persons failed:" << q.lastError().text();
		return false;
	}

	// embeddings 表：person_id 外键，vector 存为 BLOB
	if(!q.exec(
		"CREATE TABLE IF NOT EXISTS embeddings ("
		"id INTEGER PRIMARY KEY AUTOINCREMENT,"
		"person_id INTEGER NOT NULL,"
		"vec BLOB NOT NULL,"
		"FOREIGN KEY(person_id) REFERENCES persons(id)"
		")"
	)){
		qWarning() << "Create embeddings failed:" << q.lastError().text();
		return false;
	}

	return true;
}

int PersonDatabase::addPerson(const QString &name, const QString &department)
{
	QSqlQuery q(m_db);
	q.prepare("INSERT INTO persons(name, department) VALUES(:name, :dept)");
	q.bindValue(":name", name);
	q.bindValue(":dept", department);
	if(!q.exec()){
		qWarning() << "Insert person failed:" << q.lastError().text();
		return -1;
	}
	return q.lastInsertId().toInt();
}

bool PersonDatabase::addEmbedding(int personId, const std::vector<float> &embedding)
{
	if(embedding.empty()) return false;
	QSqlQuery q(m_db);
	q.prepare("INSERT INTO embeddings(person_id, vec) VALUES(:pid, :vec)");
	q.bindValue(":pid", personId);
	QByteArray blob(reinterpret_cast<const char*>(embedding.data()), static_cast<int>(embedding.size() * sizeof(float)));
	q.bindValue(":vec", blob);
	if(!q.exec()){
		qWarning() << "Insert embedding failed:" << q.lastError().text();
		return false;
	}
	return true;
}

std::vector<std::vector<float>> PersonDatabase::getEmbeddings(int personId)
{
	std::vector<std::vector<float>> out;
	QSqlQuery q(m_db);
	q.prepare("SELECT vec FROM embeddings WHERE person_id = :pid");
	q.bindValue(":pid", personId);
	if(!q.exec()){
		qWarning() << "Select embeddings failed:" << q.lastError().text();
		return out;
	}
	while(q.next()){
		QByteArray blob = q.value(0).toByteArray();
		int floats = static_cast<int>(blob.size() / sizeof(float));
		std::vector<float> v(floats);
		if(floats>0) memcpy(v.data(), blob.constData(), blob.size());
		out.push_back(std::move(v));
	}
	return out;
}
