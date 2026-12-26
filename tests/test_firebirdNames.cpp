////////////////////////////////////////////////////////////////////////////
//	Description : The names of a result's columns through the Firebird driver - whole, past the 31 characters its
//	descriptor holds. Runs where the Firebird kit is laid out beside the binary (CI's Firebird job); skips elsewhere.
////////////////////////////////////////////////////////////////////////////

#include <gtest/gtest.h>

#include <wx/filefn.h>
#include <wx/filename.h>
#include <wx/stdpaths.h>

#include <chrono>
#include <memory>

#include "backend/databaseLayer/firebird/firebirdDatabaseLayer.h"
#include "backend/databaseLayer/databaseResultSet.h"
#include "backend/databaseLayer/resultSetMetaData.h"

namespace {

class FirebirdNames : public ::testing::Test {
protected:
	std::shared_ptr<ibDatabaseLayerFirebird> layer;
	ibString dbPath;

	void SetUp() override {
		const auto now = std::chrono::steady_clock::now().time_since_epoch().count();
		dbPath = wxFileName(wxStandardPaths::Get().GetTempDir(), ibString::Format(wxT("oes_fb_names_%s_%lld.fdb"),
			::testing::UnitTest::GetInstance()->current_test_info()->name(), (long long)now)).GetFullPath();
		try {
			layer = std::make_shared<ibDatabaseLayerFirebird>();
			layer->SetUser(wxT("SYSDBA"));
			layer->SetPassword(wxT("masterkey"));
			if (!layer->Open(dbPath))
				layer.reset();
		}
		catch (...) { layer.reset(); }
		if (!layer)
			GTEST_SKIP() << "no Firebird client on this machine (" << dbPath.ToStdString() << ")";
	}
	void TearDown() override {
		if (layer && layer->IsOpen()) layer->Close();
		layer.reset();
		if (wxFileExists(dbPath)) wxRemoveFile(dbPath);
	}
};

} // namespace

// ⭐ A COLUMN IS FOUND BY THE NAME IT WAS GIVEN. The descriptor cut a name at 31 characters: the field was "not found in
// the resultset", and an accounting register's expanded opening balance read as zero (2026-12-26). Two names alike in
// their first 31 are two columns, and the metadata says them as the lookup does.
TEST_F(FirebirdNames, ANameLongerThanTheDescriptorHoldsIsFoundWhole)
{
	ibDatabaseResultSet* rs = layer->RunQueryWithResults(wxT("SELECT 1 AS fld1172_NOpeningExpandedBalanceDr, 2 AS fld1172_NOpeningExpandedBalanceCr, 3 AS fld1172 FROM RDB$DATABASE"));
	ASSERT_NE(rs, nullptr);
	ASSERT_TRUE(rs->Next());
	EXPECT_EQ(rs->GetResultInt(rs->LookupField(wxT("fld1172_NOpeningExpandedBalanceDr"))), 1);
	EXPECT_EQ(rs->GetResultInt(rs->LookupField(wxT("fld1172_NOpeningExpandedBalanceCr"))), 2);
	EXPECT_EQ(rs->GetResultInt(rs->LookupField(wxT("fld1172"))), 3);
	EXPECT_TRUE(rs->GetMetaData()->GetColumnName(2).IsSameAs(wxT("fld1172_NOpeningExpandedBalanceCr"), false))
		<< rs->GetMetaData()->GetColumnName(2).ToStdString();
	layer->CloseResultSet(rs);
}

// More names than one answer of the statement holds (32 000 bytes): the rest is asked from where it stopped.
TEST_F(FirebirdNames, EveryNameOfAWideResultIsRead)
{
	const int count = 700;
	const auto name = [](int i) { return ibString::Format(wxT("a_column_whose_name_is_as_long_as_the_engine_takes_one_%04d"), i); };
	ibString text(wxT("SELECT "));
	for (int i = 0; i < count; ++i)
		text += ibString::Format(wxT("%s%d AS "), ibString(i != 0 ? wxT(", ") : wxT("")), i) + name(i);
	ibDatabaseResultSet* rs = layer->RunQueryWithResults(wxT("%s"), text + wxT(" FROM RDB$DATABASE"));
	ASSERT_NE(rs, nullptr);
	ASSERT_TRUE(rs->Next());
	for (int i : { 0, 1, 350, count - 2, count - 1 })
		EXPECT_EQ(rs->GetResultInt(rs->LookupField(name(i))), i);
	layer->CloseResultSet(rs);
}
