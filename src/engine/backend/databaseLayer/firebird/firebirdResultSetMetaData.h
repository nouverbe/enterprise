#ifndef __FIREBIRD_RESULT_SET_METADATA_H__
#define __FIREBIRD_RESULT_SET_METADATA_H__

#include "backend/databaseLayer/resultSetMetaData.h"
#include "engine/ibase.h"

#include <vector>

class ibDatabaseResultSetMetaDataFirebird : public ibResultSetMetaData
{
public:
	// ctor: the descriptor and the columns' names whole, both the result set's
	ibDatabaseResultSetMetaDataFirebird(XSQLDA* pFields, const std::vector<ibString>& fieldNames);

	// dtor
	virtual ~ibDatabaseResultSetMetaDataFirebird() { }

	virtual int GetColumnType(int i);
	virtual int GetColumnSize(int i);
	virtual ibString GetColumnName(int i);
	virtual int GetColumnCount();

private:
	XSQLVAR* GetVariable(int nField);
	XSQLDA* m_pFields;
	const std::vector<ibString>& m_fieldNames;
};

#endif // __FIREBIRD_RESULT_SET_METADATA_H__
