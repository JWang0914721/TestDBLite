#pragma once

#include <vector>

#include "afxwin.h"

/// <summary>
/// 
///	文件头（前 32 字节）
///	偏移	长度	含义
///	0		1B	文件类型标志（0x03 = dBase III / IV / V, 0x30 = FoxPro 等）
///	1–3	3B	最后更新日期（YY MM DD），世纪通常由版本决定
///	4–7	4B	记录总数（Little Endian int32）
///	8–9	2B	首条记录偏移（即 Header 总长度）
///	10–11	2B	单条记录长度（含删除标志 1 字节）
///	12–27	16B	保留
///	28		1B	事务标志（FoxPro）
///	29		1B	编码标志（0 = 无 dBase III，0x03 = 有.cdx，0x43 = UTF - 8 变体 FoxPro 等）
///	30–31	2B	保留
/// 
/// </summary>

#pragma pack(push,1)

struct __DBFHeader__
{
	uint8_t m_nVersion;			// 0x03=dBase III/IV/V, 0x30=FoxPro, 0x43=VFP UTF-8 变体
	uint8_t m_nYear;			// 最后更新日期 YY（1900 + year）
	uint8_t m_nMonth;
	uint8_t m_nDay;
	uint32_t m_nRecordCount;	// 记录总数（小端）
	uint16_t m_nHeaderSize;		// 文件头长度（含字段描述）
	uint16_t m_nRecordSize;		// 单条记录长度（含删除标志）
	uint8_t m_acReserved1[2];	// 保留
	uint8_t m_nIncompleteTx;	// 事务标志（FoxPro）
	uint8_t m_nEncryption;		// 加密标志
	uint8_t m_acReserved2[12];	// 保留
	uint8_t m_nMDXFlag;			// 是否有 MDX（0x01 有）
	uint8_t m_nLangDrv;			// 语言驱动/编码（CP936=GBK）
	uint8_t m_acReserved3[2];
};

#pragma pack(pop)

/// <summary>
///
/// 字段描述区（每个字段 32 字节）
/// 偏移(字段内)	长度	含义
/// 0–10	11B	字段名（ASCII，不足补 0x00）
/// 11		1B	字段类型（C = 字符 N = 数值 D = 日期 L = 逻辑 M = Memo F = 浮点等）
/// 12–15	4B	字段数据在记录中的位移（通常可忽略）
/// 16		1B	字段长度（宽度，1–255）
/// 17		1B	小数位数（仅 N / F 型有效）
/// 18–31	14B	保留 / 工作区标记等
///
/// </summary>

#pragma pack(push,1)

struct __DBFField__
{
	char m_acName[11];			// 字段名（ASCII，0x00 结尾）
	uint8_t m_nType;			// 字段类型
	uint32_t m_nOffset;			// 字段在记录中的偏移（FoxPro 用，dBase 可忽略）
	uint8_t m_nLength;			// 字段长度
	uint8_t m_nDecimal;			// 小数位数（N/F 型）
	uint8_t m_acReserved1[2];
	uint8_t m_nWorkAreaId;		// 工作区 ID（FoxPro）
	uint8_t m_acReserved2[2];
	uint8_t m_nSetFields;		// SET FIELDS 标志
	uint8_t m_acReserved3[7];
	uint8_t m_nIdxFlag;			// 是否索引字段
};

/// <summary>
/// 数据记录描述
/// 偏移(记录内)	长度	含义
/// 0				1B		删除标记， 0x20->正常，0x2A->删除
/// 1-65535			不固定	数据区，各个字段数据按顺序排放
/// </summary>
struct __DBFRecordData__
{
	uint8_t	m_nDeleted;			// 0x20=正常, 0x2A=删除
	uint8_t m_acData[1];		// 字段数据，长度补固定
};

#pragma pack(pop)

enum class FieldType : char
{
	CHAR = 'C',			//字符串，定长，不足补空格
	NUMERIC = 'N',		//数字（整数/小数），以字符形式存储
	FLOAT = 'F',		//浮点数，32位
	DATE = 'D',			//日期（YYYYMMDD，8 字节）
	INTEGER = 'I',		//32位整数
	CURRENCY = 'Y',		//货币型（8 字节，固定 4 位小数）
	DATETIME = 'T',		//日期时间（8 字节，VFP）
	LOGICAL = 'L',		//逻辑值（T/F/Y/N/.NULL.）
	MEMO ='M',			//备注型（内容在 .FPT 文件中）
	GENERAL ='G',		//OLE 对象（图片、文档等）
	DOUBLE ='B',		//双精度浮点（VFP）
	VARBINARY ='Q'		//二进制数据（VFP9）
};

using namespace std;

class CDBFField : public __DBFField__
{
protected:
	friend class CDBFLite;
	__DBFRecordData__ *m_pcData;

public:
	CDBFField() {}
	CDBFField(LPCSTR lpszField, FieldType nType, int nLen, int nDec = 0);

	INT32 Integer();
	long Long();
	float Float();
	double Double();
	bool String(char* psText, int nLen);
	bool String(CStringA &sStr);
	bool String(CString &sStr);
	char Char();

	bool Assign(INT32 nValue);
	bool Assign(long nValue);
	bool Assign(float fValue);
	bool Assign(double dValue);
	bool Assign(CStringA sValue);
	bool Assign(CString sValue);
	bool Assign(char cValue);
};

/// <summary>
/// 
/// [文件头(Header)]  32 字节
/// [字段描述区(Field Subrecords)]  n个字段，每个字段 32 字节
/// [0x0D 字段结束标志]
/// [记录数据区(Records)]  每条记录 = 删除标志(1B) + 各字段数据
/// [可选 0x1A 文件结束符]
/// 
/// 每条记录固定长度 = Header 中"单条记录长度"
/// 第 1 字节 = 删除标志
/// 0x20（空格）→ 正常记录
/// 0x2A（ * ）→ 已逻辑删除（SET DELETED OFF 时仍可见）
/// 后续按字段顺序紧挨存放，无分隔符
/// C 型：ASCII 右补空格（0x20）
/// N / F 型：ASCII 数字，可带符号 / 小数点，右补空格
/// D 型：YYYYMMDD8 字节 ASCII
/// L 型：T / t / Y / y / F / f / N / n或空格
/// M 型：4 字节块号（指向.dbt / .fpt 备注文件）
/// 
/// </summary>
/// 
class CDBFLite : public __DBFHeader__
{
private:
	CStringA m_sFileName;
	CFile m_dbfFile;

	int m_nFieldCount;
	vector<CDBFField *> m_vcFields;

	size_t m_nCurRecord;
	__DBFRecordData__ *m_pcData;

	friend class CDBField;

public:
	bool Open(LPCTSTR lpszDBFFile);
	bool Create(LPCTSTR lpszDBFFile);
	bool Close();

	bool AddField(LPCSTR lpszField, FieldType nType, int nLen, int nDec = 0);
	bool Delete(size_t nRecord);
	bool Sync();
	inline int GetVersion() { return m_nVersion; }
	inline int HeaderSize() { return m_nHeaderSize; }

	inline INT32 RecordCount() { return m_nRecordCount; }
	inline INT32 RecordSize() { return m_nRecordSize; }

	bool Goto(size_t nIndex);
	inline bool Prev(size_t nCount = 1) { return Goto(m_nCurRecord - nCount); }
	inline bool Next(size_t nCount = 1) { return Goto(m_nCurRecord + nCount); }

	CDBFField *GetField(char* psName);
	CDBFField *GetField(int nIndex);
};
