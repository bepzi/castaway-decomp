#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/utility/fileutils.h"

void SplitPath(const StringBuffer& fullPath, StringBuffer& directory, StringBuffer& fileName, StringBuffer& extension)
{
    char backslash = '\\';
    char slash = '/';
    int lastSepIndex = -1;
    int count;
    for (count = fullPath.length() - 1; count >= 0; count--)
    {
        if (fullPath.charAt(count) == backslash || fullPath.charAt(count) == slash)
        {
            lastSepIndex = count;
            break;
        }
    }

    int lastDot = fullPath.length();
    for (count = lastDot - 1; count > lastSepIndex; count--)
    {
        if (fullPath.charAt(count) == '.')
        {
            lastDot = count;
            break;
        }
    }

    directory.erase();
    directory.append(fullPath, lastSepIndex + 1);
    fileName.erase();
    fileName.append(fullPath.c_str() + lastSepIndex + 1, lastDot - lastSepIndex - 1);
    extension.erase();
    extension.append(fullPath.c_str() + lastDot, -1);
}

void ExtractDirectory(const StringBuffer& path, StringBuffer& directory)
{
    StackString<kMaxPathLength> name;
    StackString<kMaxPathLength> ext;
    SplitPath(path, directory, name, ext);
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
