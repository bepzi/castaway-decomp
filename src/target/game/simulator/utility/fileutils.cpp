#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/utility/fileutils.h"

void SplitPath(const StringBuffer& fullPath, StringBuffer& directory, StringBuffer& fileName, StringBuffer& extension)
{
    int lastSepIndex = -1;
    int count = fullPath.length() - 1;
    while (count >= 0)
    {
        if (fullPath.charAt(count) == '\\' || fullPath.charAt(count) == '/')
        {
            lastSepIndex = count;
            break;
        }
        count--;
    }
    int lastDot = fullPath.length();
    count = lastDot - 1;
    while (count > lastSepIndex)
    {
        if (fullPath.charAt(count) == '.')
        {
            lastDot = count;
            break;
        }
        count--;
    }
    directory.erase();
    directory.append(fullPath, lastSepIndex + 1);
    fileName.erase();
    fileName.append(fullPath.c_str() + lastSepIndex + 1, lastDot - lastSepIndex - 1);
    extension.erase();
    extension.append(fullPath.c_str() + lastDot, -1);
}

void ExtractFileName(const StringBuffer& path, StringBuffer& name)
{
    StackString<kMaxPathLength> ext;
    StackString<kMaxPathLength> directory;
    SplitPath(path, directory, name, ext);
    name.append(ext, -1);
}

void ExtractExtension(const StringBuffer& path, StringBuffer& nameOnly, StringBuffer& ext)
{
    StackString<kMaxPathLength> directory;
    StackString<kMaxPathLength> name;
    SplitPath(path, directory, name, ext);
    nameOnly.copy(directory);
    nameOnly.append(name, -1);
}
