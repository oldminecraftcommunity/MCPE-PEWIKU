#pragma once

#include <string>
#include <vector>

struct Property {
	std::string name, value;
};
typedef std::vector<Property> Properties;

// A text file with lines `name=value`. Lines that begin with # are comments
class PropertiesFile {
public:
	explicit PropertiesFile(const std::string& path);

	const Properties& getAll() const { return properties; }
	bool has(const std::string& name) const;

	/// Adds a line to the end, the rest of the file stays as it was written
	bool append(const Property& property, const std::string& comment);

private:
	const std::string path;
	Properties properties;
	bool isEmpty;
};
