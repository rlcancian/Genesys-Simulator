#ifndef RULELIBRARY_H
#define RULELIBRARY_H

#include <map>
#include <string>
#include <vector>

class CppCompiler;

/*!
 * \brief Compiles the code of a RuleBehavior or a RuleEnvironment with a CppCompiler of the model
 * and loads the functions it exports.
 *
 * The same source is compiled only once: build() returns at once when nothing changed, and a
 * library compiled before, in this or another execution, is reused from a cache directory of the
 * user. A library is never unloaded, because objects created by its code may remain in world models
 * and messages after the code changes.
 */
class RuleLibrary {
public:
	/*! \brief Compiles \p source, unless it was already compiled, and loads \p symbols. Returns false with the compiler errors. */
	bool build(CppCompiler* compiler, const std::string& source, const std::vector<std::string>& symbols, std::string& errorMessage);
	void* symbol(const std::string& name) const;
	/*! \brief Gives file names to a CppCompiler that has none, as CppForG does, because its check requires them. build() replaces them while it compiles. */
	static void Prepare(CppCompiler* compiler);
	/*! \brief Number of times the compiler ran for this library. */
	unsigned int getCompilations() const;

private:
	std::string _signature;
	std::map<std::string, void*> _symbols;
	unsigned int _compilations = 0;
};

#endif /* RULELIBRARY_H */
