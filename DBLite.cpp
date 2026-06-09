#include "pch.h"

#include <string.h>

#include "DBLite.h"

using namespace std;

/// <summary>
/// class CDBLiet function
/// </summary>

bool CDBFLite::Open(LPCTSTR lpszDBFFile)
{
	m_sFileName = lpszDBFFile;

	m_dbfFile.Open(lpszDBFFile, CFile::modeReadWrite | CFile::typeBinary);
	auto *header = dynamic_cast<__DBFHeader__*>(this);
	m_dbfFile.Read(header, sizeof(__DBFHeader__));

	m_nFieldCount = ((m_nHeaderSize - sizeof(__DBFHeader__)) / sizeof(__DBFField__));
	m_pcData = (__DBFRecordData__*) new char[m_nRecordSize];

	for (int i = 0; i < m_nFieldCount; i++) {
		CDBFField* pField = new CDBFField;
		auto *field = dynamic_cast<__DBFField__ *>(pField);
		m_dbfFile.Read(field, sizeof(__DBFField__));
		pField->m_pcData = m_pcData;
		m_vcFields.push_back(pField);
	}

	m_nCurRecord = 0;
	m_dbfFile.Read(m_pcData, m_nRecordSize);
	return true;
}
bool CDBFLite::Create(LPCTSTR lpszDBFFile)
{
	auto * pHeader = dynamic_cast<__DBFHeader__*>(this);
	pHeader->m_nVersion = 0x03;
	
	CTime tm = CTime::GetCurrentTime();
	pHeader->m_nYear = tm.GetYear() - 1990;
	pHeader->m_nMonth = tm.GetMonth();
	pHeader->m_nDay = tm.GetDay();

	pHeader->m_nHeaderSize = (uint16_t)(sizeof(__DBFHeader__) + m_vcFields.size() * sizeof(__DBFField__) + 1);
	pHeader->m_nRecordCount = 0;
	
	pHeader->m_nRecordSize = 1;		// delete flag
	for (int i = 0; i < m_vcFields.size(); i++)
		pHeader->m_nRecordSize += m_vcFields[i]->m_nLength;

	m_dbfFile.Open(lpszDBFFile, CFile::modeCreate | CFile::modeReadWrite | CFile::typeBinary);
	m_dbfFile.Write(pHeader, sizeof(__DBFHeader__));
	
	m_pcData = (__DBFRecordData__*)new char[m_nRecordSize];
	memset(m_pcData, 0x20, m_nRecordSize);

	for (int i = 0; i < m_vcFields.size(); i++) {
		auto pField = dynamic_cast<__DBFField__*>(m_vcFields[i]);
		m_vcFields[i]->m_pcData = m_pcData;
		m_dbfFile.Write(pField, sizeof(__DBFField__));
	}
	m_dbfFile.Write("\x0D\x1a", 2);		//0x0d header end, 0x1a file end
	m_nCurRecord = 0;
	return true;
}

bool CDBFLite::Close()
{
	delete m_pcData;

	CDBFField* pField;
	for (int i = 0; i < m_vcFields.size(); i++) {
		pField = m_vcFields[i];
		delete pField;
	}
	m_vcFields.clear();
	m_dbfFile.Close();
	return false;
}

bool CDBFLite::AddField(LPCSTR lpszField, FieldType nType, int nLen, int nDec)
{
	CDBFField* pField = new CDBFField(lpszField, nType, nLen, nDec);
	m_vcFields.push_back(pField);
	return true;
}

bool CDBFLite::Delete(size_t nRecord)
{
	if (nRecord >= m_nRecordCount)
		return false;

	m_nCurRecord = nRecord;
	m_dbfFile.Seek(m_nCurRecord * m_nRecordSize + m_nHeaderSize, CFile::begin);
	m_dbfFile.Read(m_pcData, m_nRecordSize);

	m_pcData->m_nDeleted = 0x2A;

	m_dbfFile.Seek(m_nCurRecord * m_nRecordSize + m_nHeaderSize, CFile::begin);
	m_dbfFile.Write(m_pcData, m_nRecordSize);
	return true;
}

bool CDBFLite::Sync()
{
	m_dbfFile.Seek(m_nCurRecord * m_nRecordSize + m_nHeaderSize, CFile::begin);
	m_dbfFile.Write(m_pcData, m_nRecordSize);
	return true;
}

bool CDBFLite::Goto(size_t nIndex)
{
	if (nIndex >= m_nRecordCount)
		return false;

	m_nCurRecord = nIndex;
	m_dbfFile.Seek(m_nCurRecord * m_nRecordSize + m_nHeaderSize, CFile::begin);
	m_dbfFile.Read(m_pcData, m_nRecordSize);
	return true;
}

CDBFField* CDBFLite::GetField(char* psName)
{
	for (int idx = 0; idx < m_nFieldCount; idx++) {
		auto& pField = m_vcFields[idx];
		if (!_strnicmp(pField->m_acName, psName, 11))
			return pField;
	}

	return nullptr;
}

CDBFField* CDBFLite::GetField(int nIndex)
{
	if (nIndex >= m_nFieldCount)
		return nullptr;

	return m_vcFields[nIndex];
}



/// <summary>
/// class CDBField function
/// </summary>

CDBFField::CDBFField(LPCSTR lpszField, FieldType nType, int nLen, int nDec)
{
	strncpy_s(m_acName, lpszField, 11);
	m_nType = (uint8_t)nType;
	m_nLength = nLen;
	m_nDecimal = nDec;
}

INT32 CDBFField::Integer()
{
	if (m_pcData != NULL) {
		return *(INT32 *)&m_pcData->m_acData[m_nOffset];
	}

	return -1;
}

long CDBFField::Long()
{
	if (m_pcData != NULL) {
		return *(long *)&m_pcData->m_acData[m_nOffset];
	}

	return -1;
}

float CDBFField::Float()
{
	if (m_pcData != NULL) {
		return *(float *)&m_pcData->m_acData[m_nOffset];
	}

	return -1;
}

double CDBFField::Double()
{
	if (m_pcData != NULL) {
		return *(double *)&m_pcData->m_acData[m_nOffset];
	}

	return -1;
}

bool CDBFField::String(char *psText, int nLen)
{
	if (m_pcData == nullptr)
		return false;
	
	if (nLen > m_nLength)
		nLen = m_nLength;
	memcpy(psText, &m_pcData->m_acData[m_nOffset], nLen);
	psText[nLen] = 0;
	return true;
}

bool CDBFField::String(CStringA& sStr)
{
	if (m_pcData == nullptr)
		return false;

	for (int i = 0; i < m_nLength; i++)
		sStr += m_pcData->m_acData[m_nOffset + i];
	return true;
}

bool CDBFField::String(CString& sStr)
{
	if (m_pcData == nullptr)
		return false;

	for (int i = 0; i < m_nLength; i++)
		sStr += m_pcData->m_acData[m_nOffset + i];
	return true;
}

char CDBFField::Char()
{
	if (m_pcData != NULL) {
		return *(char *)&m_pcData->m_acData[m_nOffset];
	}

	return -1;
}

bool CDBFField::Assign(INT32 nValue)
{
	if (m_pcData == nullptr)
		return false;
	*(INT32 *)& m_pcData->m_acData[m_nOffset] = nValue;
	return true;
}

bool CDBFField::Assign(long nValue)
{
	if (m_pcData == nullptr)
		return false;
	*(long *)&m_pcData->m_acData[m_nOffset] = nValue;
	return true;
}

bool CDBFField::Assign(float fValue)
{
	if (m_pcData == nullptr)
		return false;
	*(float *)&m_pcData->m_acData[m_nOffset] = fValue;
	return true;
}

bool CDBFField::Assign(double dValue)
{
	if (m_pcData == nullptr)
		return false;
	*(double *)&m_pcData->m_acData[m_nOffset] = dValue;
	return true;
}

bool CDBFField::Assign(CStringA sValue)
{
	for (int i = sValue.GetLength(); i < m_nLength; i++)
		sValue += '\x20';

	memcpy(&m_pcData->m_acData[m_nOffset], sValue.GetBuffer(), m_nLength);
	return true;
}

bool CDBFField::Assign(CString sValue)
{
	CStringA sTemp(sValue);

	for (int i = sTemp.GetLength(); i < m_nLength; i++)
		sTemp += '\x20';

	memcpy(&m_pcData->m_acData[m_nOffset], sTemp.GetBuffer(), m_nLength);
	return true;
}

bool CDBFField::Assign(char cValue)
{
	if (m_pcData == nullptr)
		return false;
	*(char *)&m_pcData->m_acData[m_nOffset] = cValue;
return true;
}
