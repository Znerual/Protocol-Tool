#include "pch.h"

#include "../ProtocollTool/conversions.h"
#include "../ProtocollToolLinux/file_manager_linux.h"
#include "../ProtocollToolLinux/commands_linux.h"

#include <boost/date_time/gregorian/gregorian.hpp>

#include <cstdlib>
#include <fstream>
#include <sys/stat.h>

using namespace std;
namespace fs = std::filesystem;

// defined next to main() in the application
COMMAND_INPUT auto_input;
map<string, int> tag_count;
unordered_map<int, string> mode_names;

static time_t to_time(int year, int month, int day)
{
	tm t = boost::gregorian::to_tm(boost::gregorian::date(year, month, day));
	return mktime(&t);
}

TEST(Dates, yesterday)
{
	time_t now = time(NULL);
	time_t result;
	ASSERT_EQ(str2date(result, "y"), CONV_SUCCESS);
	tm expected = boost::gregorian::to_tm(boost::gregorian::date_from_tm(get_localtime(now)) - boost::gregorian::days(1));
	EXPECT_EQ(result, mktime(&expected));
}

TEST(Dates, days_that_do_not_exist)
{
	time_t result;
	EXPECT_EQ(str2date(result, "31.6"), CONV_INCONVERTIBLE);
	EXPECT_EQ(str2date(result, "29.2.2023"), CONV_INCONVERTIBLE);
	EXPECT_EQ(str2date(result, "1.1.99"), CONV_INCONVERTIBLE);
	EXPECT_EQ(str2date(result, "99999999999.1.2023"), CONV_INCONVERTIBLE);
	EXPECT_EQ(str2date(result, "29.2.2024"), CONV_SUCCESS);
	EXPECT_EQ(result, to_time(2024, 2, 29));
}

TEST(Dates, file_names_without_date)
{
	time_t result;
	EXPECT_EQ(str2date_short(result, "todo"), CONV_INCONVERTIBLE);
	EXPECT_EQ(str2date_short(result, "31022023a"), CONV_INCONVERTIBLE);
}

class Programs : public ::testing::Test
{
protected:
	fs::path dir;
	string old_path = getenv("PATH");
	PATHS paths;

	void SetUp() override
	{
		char name[] = "/tmp/protocol-tool-XXXXXX";
		dir = mkdtemp(name);
		// the tested characters would run a command in a shell
		paths.base_path = dir / "My notes; touch injected";
		paths.tmp_path = "Tmp";
		fs::create_directories(paths.base_path / paths.tmp_path);
		fs::create_directories(dir / "bin");
		setenv("PATH", ((dir / "bin").string() + ":" + old_path).c_str(), 1);
	}

	void TearDown() override
	{
		setenv("PATH", old_path.c_str(), 1);
		fs::remove_all(dir);
	}

	// installs a program that writes its arguments to a file, one per line
	void fake_program(const string& name, int exit_code)
	{
		const fs::path program = dir / "bin" / name;
		ofstream(program) << "#!/bin/sh\nprintf '%s\\n' \"$@\" > '" << (dir / "args").string() << "'\nexit " << exit_code << "\n";
		chmod(program.c_str(), 0755);
	}

	vector<string> arguments()
	{
		vector<string> args;
		ifstream file(dir / "args");
		for (string line; getline(file, line);)
			args.push_back(line);
		return args;
	}
};

TEST_F(Programs, file_name_is_one_argument)
{
	fake_program("xdg-open", 0);
	Log logger(dir / "log.txt", false);
	const fs::path file = paths.base_path / "a b $(touch injected).md";
	open_file(logger, paths, file);
	EXPECT_EQ(arguments(), vector<string>{file.string()});
}

TEST_F(Programs, pandoc_arguments_and_exit_code)
{
	fake_program("pandoc", 3);
	EXPECT_EQ(convert_document_to("html", "html", paths, "tmp show.md", "show"), 3);
	const string tmp = (paths.base_path / paths.tmp_path).string();
	EXPECT_EQ(arguments(), (vector<string>{"-f", "markdown", tmp + "/tmp show.md", "-t", "html", "-o", tmp + "/show.html"}));
}

class Filter : public ::testing::Test
{
protected:
	vector<string> run(map<OA, vector<string>> args)
	{
		Log logger("/dev/null", false);
		PATHS paths;
		Config conf;
		int active_mode = -1;
		vector<string> mode_tags;
		map<string, vector<string>> tag_map = {
			{"Files/01062023a.md", {"work"}}, {"Files/02062023b.md", {"home"}}, {"Files/todo.md", {"home"}} };
		vector<string> selection = { "Files/01062023a.md", "Files/02062023b.md", "Files/todo.md" };
		vector<OA> flags;
		filter_notes(&logger, &paths, &conf, &active_mode, &mode_tags, &tag_map, &selection, flags, args);
		return selection;
	}
};

TEST_F(Filter, excluded_tags)
{
	EXPECT_EQ(run({ {OA::NTAGS, {"home"}} }), vector<string>{"Files/01062023a.md"});
}

TEST_F(Filter, version)
{
	EXPECT_EQ(run({ {OA::VERS_R, {"b"}} }), vector<string>{"Files/02062023b.md"});
}

TEST_F(Filter, date_skips_names_without_date)
{
	EXPECT_EQ(run({ {OA::DATE_R, {"1.6.2023"}} }), vector<string>{"Files/01062023a.md"});
	EXPECT_EQ(run({ {OA::DATE_R, {"1.6.2023-2.6.2023"}} }).size(), 2);
}

TEST_F(Filter, invalid_date_keeps_the_selection)
{
	EXPECT_EQ(run({ {OA::DATE_R, {"31.6.2023"}} }).size(), 3);
}
