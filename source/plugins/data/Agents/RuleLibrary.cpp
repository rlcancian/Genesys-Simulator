#include "RuleLibrary.h"

#include "RuleCode.h"
#include "plugins/data/ExternalIntegration/CppCompiler.h"

#include <cstdio>
#include <dlfcn.h>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>

using namespace GenesysKernel;

#ifndef GENESYS_CPPFORG_INSTALL_INCLUDE_ROOT
// The same place where CppForG finds the headers of an installed GenESyS.
#define GENESYS_CPPFORG_INSTALL_INCLUDE_ROOT "share/genesys/source"
#endif

namespace fs = std::filesystem;

namespace {
const char* API_HEADER = "plugins/data/Agents/RuleCode.h";

// Directory with the GenESyS headers: installed next to the application or, in a development build, the source tree.
std::string includeRoot() {
	std::error_code error;
	const fs::path executable = fs::read_symlink("/proc/self/exe", error);
	if (!error) {
		for (fs::path directory = executable.parent_path(); !directory.empty(); directory = directory.parent_path()) {
			const fs::path candidate = directory / GENESYS_CPPFORG_INSTALL_INCLUDE_ROOT;
			if (fs::exists(candidate / API_HEADER, error)) {
				return fs::absolute(candidate).string();
			}
			if (directory.parent_path() == directory) {
				break;
			}
		}
	}
	const fs::path source = fs::path(__FILE__).parent_path().parent_path().parent_path().parent_path();
	return fs::exists(source / API_HEADER, error) ? fs::absolute(source).string() : "";
}

std::string read(const fs::path& path) {
	std::ifstream file(path, std::ios::binary);
	std::ostringstream content;
	content << file.rdbuf();
	return content.str();
}

bool write(const fs::path& path, const std::string& content) {
	std::ofstream file(path, std::ios::binary | std::ios::trunc);
	file << content;
	return file.good();
}

// Cache of this user, which only he can write. Empty when the directory cannot be trusted.
fs::path cacheDirectory() {
	std::error_code error;
	const fs::path directory = fs::temp_directory_path(error) / ("genesys-rule-code-" + std::to_string(::getuid()));
	fs::create_directories(directory, error);
	struct stat info {};
	if (::lstat(directory.c_str(), &info) != 0 || !S_ISDIR(info.st_mode) || info.st_uid != ::getuid() || ::chmod(directory.c_str(), 0700) != 0) {
		return {};
	}
	return directory;
}

// Private directory used when the cache cannot be trusted.
fs::path privateDirectory() {
	std::error_code error;
	std::string pattern = (fs::temp_directory_path(error) / "genesys-rule-code-XXXXXX").string();
	return ::mkdtemp(pattern.data()) != nullptr ? fs::path(pattern) : fs::path();
}

// The error lines of the compiler, without the lines of its verbose output.
std::string errorLines(const std::string& output) {
	std::istringstream lines(output);
	std::string errors;
	for (std::string line; std::getline(lines, line);) {
		if (line.find("error") != std::string::npos) {
			errors += line + "\n";
		}
	}
	return errors.empty() ? output : errors;
}
}

bool RuleLibrary::build(CppCompiler* compiler, const std::string& source, const std::vector<std::string>& symbols, std::string& errorMessage) {
	const std::string root = includeRoot();
	if (root.empty()) {
		errorMessage += "the GenESyS headers needed to compile the code were not found. ";
		return false;
	}
	// The header of the API is part of the signature, so a library compiled with another version is never reused.
	const std::string code = source + "\nextern \"C\" std::size_t genesysRuleCodeLayout() { return rule::CodeLayout(); }\n";
	const std::string signature = code + "\n" + compiler->getCompilerCommand() + "\n" + compiler->getFlagsGeneral() + "\n"
			+ compiler->getFlagsDynamicLibrary() + "\n" + compiler->getObjectFiles() + "\n" + root + "\n" + read(fs::path(root) / API_HEADER);
	if (signature == _signature) {
		return true;
	}
	_signature.clear();
	_symbols.clear();

	const fs::path cache = cacheDirectory();
	const fs::path directory = !cache.empty() ? cache : privateDirectory();
	if (directory.empty()) {
		errorMessage += "no directory to compile the code. ";
		return false;
	}
	char hash[32];
	std::snprintf(hash, sizeof(hash), "%016zx", std::hash<std::string>{}(signature));
	const fs::path library = directory / (std::string(hash) + ".so");
	const fs::path signatureFile = directory / (std::string(hash) + ".signature");
	std::error_code error;
	if (cache.empty() || !fs::exists(library, error) || read(signatureFile) != signature) {
		// Files of this process, renamed at the end, so parallel executions never load a library being written.
		const std::string unique = std::string(hash) + "-" + std::to_string(::getpid()) + "-" + std::to_string(_compilations);
		const fs::path sourceFile = directory / (unique + ".cpp");
		const fs::path output = directory / (unique + ".so");
		if (!write(sourceFile, code)) {
			errorMessage += "unable to write " + sourceFile.string() + ". ";
			return false;
		}
		const std::string flags = compiler->getFlagsGeneral();
		const std::string sourceFilename = compiler->getSourceFilename();
		const std::string outputFilename = compiler->getOutputFilename();
		const std::string tempDir = compiler->getTempDir();
		compiler->setSourceFilename(sourceFile.string());
		compiler->setOutputFilename(output.string());
		compiler->setTempDir(directory.string());
		compiler->setFlagsGeneral(flags + " -I\"" + root + "\"");
		const CppCompiler::CompilationResult result = compiler->compileToDynamicLibrary();
		compiler->setFlagsGeneral(flags);
		compiler->setSourceFilename(sourceFilename);
		compiler->setOutputFilename(outputFilename);
		compiler->setTempDir(tempDir);
		_compilations++;
		fs::remove(sourceFile, error);
		if (!result.success) {
			fs::remove(output, error);
			errorMessage += errorLines(result.compilationErrOutput.empty() ? result.compilationStdOutput : result.compilationErrOutput);
			return false;
		}
		const fs::path signatureTemp = directory / (unique + ".signature");
		if (!write(signatureTemp, signature)) {
			errorMessage += "unable to write " + signatureTemp.string() + ". ";
			return false;
		}
		fs::rename(output, library, error);
		if (error) {
			errorMessage += "unable to keep the compiled library: " + error.message() + ". ";
			return false;
		}
		// Without the signature the library is compiled again in the next execution, which is still correct.
		fs::rename(signatureTemp, signatureFile, error);
	}

	void* handle = ::dlopen(library.c_str(), RTLD_NOW | RTLD_LOCAL);
	if (handle == nullptr) {
		const char* reason = ::dlerror();
		errorMessage += std::string("unable to load the compiled library: ") + (reason != nullptr ? reason : "") + ". ";
		return false;
	}
	// Headers changed after GenESyS was built would make the code read the data with another layout.
	auto layout = reinterpret_cast<std::size_t (*)()>(::dlsym(handle, "genesysRuleCodeLayout"));
	if (layout == nullptr || layout() != rule::CodeLayout()) {
		errorMessage += "the code was compiled with headers different from those of this GenESyS build. ";
		return false;
	}
	for (const std::string& name : symbols) {
		void* address = ::dlsym(handle, name.c_str());
		if (address == nullptr) {
			errorMessage += "the compiled library has no function " + name + ". ";
			return false;
		}
		_symbols[name] = address;
	}
	_signature = signature;
	return true;
}

void RuleLibrary::Prepare(CppCompiler* compiler) {
	if (compiler != nullptr && compiler->getSourceFilename().empty()) {
		compiler->setSourceFilename(compiler->getName() + ".cpp");
	}
	if (compiler != nullptr && compiler->getOutputFilename().empty()) {
		compiler->setOutputFilename(compiler->getName() + ".so");
	}
}

void* RuleLibrary::symbol(const std::string& name) const {
	auto it = _symbols.find(name);
	return it != _symbols.end() ? it->second : nullptr;
}

unsigned int RuleLibrary::getCompilations() const {
	return _compilations;
}
