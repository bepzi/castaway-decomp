#ifndef TARGET_GAME_SIMULATOR_UTILITY_FILEUTILS_H
#define TARGET_GAME_SIMULATOR_UTILITY_FILEUTILS_H

class StringBuffer;

void ExtractFileName(const StringBuffer& path, StringBuffer& name);
void ExtractExtension(const StringBuffer& path, StringBuffer& nameOnly, StringBuffer& ext);

#endif
