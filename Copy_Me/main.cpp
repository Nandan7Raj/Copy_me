#include <iostream>
#include <filesystem>
#include <exception>
#include<boost/program_options.hpp>
#include "FileCopier.h"

namespace fs = std::filesystem;
namespace po = boost::program_options;

int main(int argc, char* argv[]) {
	po::options_description desc("Options");
	desc.add_options()
		("help,h", "show this help message")
		("source,s", po::value<std::string>()->required(), "source file")
		("target,t", po::value<std::string>()->required(), "target file");

	po::positional_options_description pos;
	pos.add("source", 1).add("target", 1);

	po::variables_map vm;
	try {
		po::store(po::command_line_parser(argc, argv).options(desc).positional(pos).run(), vm);
		if (vm.count("help")) {
			std::cout << "Usage: copy_me [-s] <source_file> [-t] <target_file>\n" << desc << "\n";
			return 0;
		}
		po::notify(vm);
	}
	catch (const po::error& e) {
		std::cerr << "Error: " << e.what() << "\n" << desc << "\n";
		return 1;
	}

	const fs::path source_path = vm["source"].as<std::string>();
	const fs::path target_path = vm["target"].as<std::string>();

	if (!fs::exists(source_path) || !fs::is_regular_file(source_path)) {
		std::cerr << "Error: Source file does not exist or is not a regular file: " << source_path << "\n";
		return 1;
	}

	if (fs::exists(target_path)) {
		std::cerr << "Error: Target file already exists: " << target_path << " (Aborting for safety)\n";
		return 1;
	}

	if (execute_copy(source_path, target_path)) {
		std::cout << "Successfully copied " << source_path << " to " << target_path << " using 2 threads.\n";
		return 0;
	}

	std::cerr << "Error: Copy operation failed.\n";
	return 1;
}