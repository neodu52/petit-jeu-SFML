#include "FileUtil.hpp"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

namespace
{
    std::string lower(std::string s)
    {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }
}

namespace FileUtil
{
    bool writeAtomic(const std::string& path, const std::string& content, bool keepBackup)
    {
        std::error_code ec;

        fs::path parent = fs::path(path).parent_path();
        if (!parent.empty())
            fs::create_directories(parent, ec);

        const std::string tmp = path + ".tmp";
        {
            std::ofstream out(tmp, std::ios::binary);
            if (!out.is_open())
                return false;
            out << content;
            out.flush();
            if (!out)
            {
                out.close();
                fs::remove(tmp, ec);
                return false;
            }
        }

        if (keepBackup && fs::exists(path, ec))
            fs::copy_file(path, path + ".bak", fs::copy_options::overwrite_existing, ec);

        ec.clear();
        fs::copy_file(tmp, path, fs::copy_options::overwrite_existing, ec);
        if (ec)
        {
            fs::remove(tmp, ec);
            return false;
        }

        fs::remove(tmp, ec);
        return true;
    }

    bool exists(const std::string& path)
    {
        std::error_code ec;
        return fs::exists(path, ec);
    }

    bool copyFile(const std::string& from, const std::string& to)
    {
        std::error_code ec;
        fs::path parent = fs::path(to).parent_path();
        if (!parent.empty())
            fs::create_directories(parent, ec);

        ec.clear();
        return fs::copy_file(from, to, fs::copy_options::overwrite_existing, ec) && !ec;
    }

    std::vector<std::string> listStems(const std::string& folder, const std::vector<std::string>& extensions)
    {
        std::vector<std::string> result;
        std::error_code ec;

        if (!fs::is_directory(folder, ec))
            return result;

        for (const auto& entry : fs::directory_iterator(folder, ec))
        {
            if (!entry.is_regular_file())
                continue;

            std::string ext = lower(entry.path().extension().string());
            if (std::find(extensions.begin(), extensions.end(), ext) != extensions.end())
                result.push_back(entry.path().stem().string());
        }

        std::sort(result.begin(), result.end());
        result.erase(std::unique(result.begin(), result.end()), result.end());
        return result;
    }
}
