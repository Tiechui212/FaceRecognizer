#ifndef PERSONDATABASE_H
#define PERSONDATABASE_H

#include <QString>
#include <QSqlDatabase>
#include <vector>

class PersonDatabase
{
public:
	PersonDatabase();
	~PersonDatabase();

	// 打开或创建数据库文件
	bool open(const QString &path);

	// 建表（如果不存在）
	bool createTables();

	// 插入人员，返回新插入的 person_id，失败返回 -1
	int addPerson(const QString &name, const QString &department);

	// 添加 embedding（以 float 数组二进制存储）
	bool addEmbedding(int personId, const std::vector<float> &embedding);

	// 读取某人的所有 embedding
	std::vector<std::vector<float>> getEmbeddings(int personId);

private:
	QSqlDatabase m_db;
};

#endif // PERSONDATABASE_H
