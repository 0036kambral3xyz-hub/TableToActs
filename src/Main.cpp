#include <cstdlib>
#include <iostream>

#include <SDL3/SDL.h>
#include "../lib/Papers/lib/miniz/miniz.h"

import Papers;

ACTL::String appDir = {};

Papers::Table table = {};

bool procAll = false;

void ShowError(const ACTL::String::View& message) noexcept {
    SDL_ShowSimpleMessageBox(
        SDL_MESSAGEBOX_ERROR,
        "TableToActs",
        message.begin(),
        nullptr
    );
}

void ShowInfo(const ACTL::String::View& message) noexcept {
    SDL_ShowSimpleMessageBox(
        SDL_MESSAGEBOX_INFORMATION,
        "TableToActs",
        message.begin(),
        nullptr
    );
}

struct ItemData {
    ACTL::String name;

    ACTL::String prodYear;

    ACTL::String recDate;

    ACTL::String expDate;

    ACTL::String invNumber;

    ACTL::String cost;

    ACTL::String debit;

    ACTL::String credit;

    ACTL::String group;

    ACTL::String norm;
};

std::ostream& operator <<(std::ostream& ostream, const ItemData& itemData) noexcept {
    ostream << itemData.name << ", " << itemData.recDate << ", " << itemData.prodYear << ", ";

    ostream << itemData.expDate << ", " << itemData.invNumber << ", ";

    return ostream << itemData.cost;
}

struct Zip {
    class File {
        void* data = nullptr;

        ACTL::u64 size = 0;
        
    public:
        friend Zip;

        ACTL::String name = {};

        File() noexcept {};

        File(const File& other) noexcept {
            operator=(other);
        }

        File(File&& other) noexcept {
            operator=(ACTL::Move(other));
        }

        ~File() noexcept {
            free(data);
        }

        File& operator =(const File& other) noexcept {
            if (data) {
                free(data);

                data = nullptr;

                size = 0;

                name.Clear();
            }

            if (!other.data)
                return *this;

            name = other.name;

            data = malloc(other.size);

            size = other.size;

            memcpy(data, other.data, size);

            return *this;
        }

        File& operator =(File&& other) noexcept {
            if (data)
                free(data);

            name = ACTL::Move(other.name);

            data = other.data;

            other.data = nullptr;

            size = other.size;

            other.size = 0;

            return *this;
        }

        const void* getData() const noexcept {
            return data;
        }

        ACTL::u64 getSize() const noexcept {
            return size;
        }

        void SetData(const void* data, ACTL::u64 size) noexcept {
            free(this->data);

            this->data = malloc(size);

            memcpy(this->data, data, size);

            this->size = size;
        }
    };

    ACTL::Array<File> files = {};

    bool Load(const ACTL::String& file) noexcept {
        mz_zip_archive archive;

        memset(&archive, 0, sizeof(mz_zip_archive));

        if (!mz_zip_reader_init_file(&archive, file.begin(), 0))
            return false;

        unsigned allFileCount = mz_zip_reader_get_num_files(&archive);

        for (unsigned i = 0; i < allFileCount; i++) {
            mz_zip_archive_file_stat fileStat;

            if (!mz_zip_reader_file_stat(&archive, i, &fileStat))
                return false;

            if (mz_zip_reader_is_file_a_directory(&archive, i))
                continue;

            auto& f = files.EmplaceBack();

            f.name = fileStat.m_filename;

            f.data = mz_zip_reader_extract_to_heap(
                &archive,
                i,
                &f.size,
                0
            );

            if (!f.data)
                return false;
        }

        mz_zip_reader_end(&archive);

        return true;
    }

    bool SaveAs(const ACTL::String& path) noexcept {
        mz_zip_archive archive;

        memset(&archive, 0, sizeof(mz_zip_archive));

        if (!mz_zip_writer_init_file(&archive, path.begin(), 0))
            return false;

        for (auto& file : files) {
            auto result = mz_zip_writer_add_mem(
                &archive,
                file.name.begin(), 
                file.getData(), 
                file.getSize(), 
                MZ_DEFAULT_COMPRESSION
            );

            if (!result)
                return false;
        }

        if (!mz_zip_writer_finalize_archive(&archive))
            return false;

        if (!mz_zip_writer_end(&archive))
            return false;

        return true;
    }

    ACTL::Option<File&> Find(const ACTL::String& name) noexcept {
        for (auto& file : files)
            if (file.name == name)
                return file;

        return ACTL::Void();
    }

    ACTL::Option<const File&> Find(const ACTL::String& name) const noexcept {
        for (auto& file : files)
            if (file.name == name)
                return file;

        return ACTL::Void();
    }
};

Zip docTempl = {};

Zip docTempl2 = {};

void FixCost(ACTL::String& cost) {
    unsigned symIndex = 0;

    while (true) {
        if (symIndex >= cost.getByteLength()) {
            cost += ".00"_str;
            
            return;
        }

        auto symbol = cost.begin()[symIndex];

        symIndex += 1;

        if (symbol == ',' || symbol == '.')
            break;
    }

    unsigned fracPart = 0;

    for (int i = 0; i < 3; i++) {
        if (symIndex >= cost.getByteLength())
            break;

        fracPart *= 10;

        fracPart += cost.begin()[symIndex] - '0';

        symIndex += 1;
    }

    while (cost.end()[-1] != ',' && cost.end()[-1] != '.')
        cost.EraseBack();

    if (fracPart >= 100) {
        bool inc = (fracPart % 10) >= 5;

        fracPart /= 10;

        if (inc) {
            fracPart += 1;

            if (fracPart == 100)
                fracPart = 99;
        }
    }

    if (fracPart < 10)
        cost.EmplaceBack('0'_sym);

    cost << fracPart;
}

void ReplaceTag(const ACTL::String::View& tag, const ACTL::String& item, std::string& data) noexcept {
    while (true) {
        auto i = data.find(tag.begin());

        if (i == std::string::npos)
            break;

        data.erase(i, tag.getByteLength());

        data.insert(data.begin() + i, item.begin(), item.end());
    }
}

ACTL::String GetDay(const ACTL::String& date) noexcept {
    ACTL::String result = {};

    for (auto i : date) {
        if (i == '.')
            break;

        result.EmplaceBack(*ACTL::Symbol::FromChar(i));
    }

    return result;
}

ACTL::String GetMonth(const ACTL::String& date) noexcept {
    ACTL::String result = {};

    bool m = false;

    for (auto i : date) {
        if (i == '.') {
            if (m)
                break;
            else
                m = true;
        }

        if (m)
            result.EmplaceBack(*ACTL::Symbol::FromChar(i));
    }

    result.EraseStrict(0);

    return result;
}

ACTL::String GetYear(const ACTL::String& date) noexcept {
    ACTL::String result = {};

    int y = 0;

    for (auto i : date) {
        if (y == 2) {
            result.EmplaceBack(*ACTL::Symbol::FromChar(i));

            continue;
        }

        if (i == '.')
            y += 1;
    }

    return result;
}

bool CreateNewAct(const ItemData& itemData, const Zip& templ, const ACTL::String::View& folder) noexcept {
    if (!itemData.invNumber)
        return true;

    Zip zip = templ;

    auto f = zip.Find("word/document.xml"_str);

    if (!f)
        return false;

    std::string data(static_cast<const char*>(f->getData()), f->getSize());

    ReplaceTag("{{ назва_засобу }}"_str, itemData.name, data);

    ReplaceTag("{{ день_надх }}"_str, GetDay(itemData.recDate), data);

    ReplaceTag("{{ місяць_надх }}"_str, GetMonth(itemData.recDate), data);

    ReplaceTag("{{ рік_надх }}"_str, GetYear(itemData.recDate), data);

    ReplaceTag("{{ рік_вип }}"_str, itemData.prodYear, data);

    ReplaceTag("{{ дата_вве }}"_str, itemData.expDate, data);

    ReplaceTag("{{ номер_засобу }}"_str, itemData.invNumber, data);

    ReplaceTag("{{ перв_варт }}"_str, itemData.cost, data);

    ReplaceTag("{{ дебет_рах }}"_str, itemData.debit, data);

    ReplaceTag("{{ кред_рах }}"_str, itemData.credit, data);

    ReplaceTag("{{ група }}"_str, itemData.group, data);

    ReplaceTag("{{ норми_ав }}"_str, itemData.norm, data);

    f->SetData(data.data(), data.size());

    if (!zip.SaveAs(appDir + folder + "/"_str + itemData.invNumber + ".docx"_str))
        return false;

    return true;
}

bool ProcessRow(const Papers::Table::Row& row) noexcept {
    try {
        auto cell = row[15];

        if (!cell)
            return true;

        if (cell->GetString() != "1"_str && !procAll)
            return true;

        ItemData itemData = {};

        itemData.name = row[0]->GetString();

        row[1]->IfString([&](const ACTL::String& string) {
            itemData.recDate = string;
        }).IfTime([&](const Papers::Time& time) {
            itemData.recDate << time.date;
        });

        if (itemData.recDate.getByteLength() > 3 && itemData.recDate[1] != '.'_sym && itemData.recDate[2] != '.'_sym) {
            ACTL::i64 t;

            t << itemData.recDate;

            t -= 25569;

            Papers::Date date = Papers::Date::FromUnixTime(t * 86400);

            itemData.recDate.Clear();

            itemData.recDate << date;
        }

        row[2]->IfString([&](const ACTL::String& string) {
            itemData.prodYear = string;
        }).IfTime([&](const Papers::Time& time) {
            itemData.prodYear << time.date.getYear();
        });

        if (itemData.prodYear.getByteLength() > 3 && itemData.prodYear[1] != '.'_sym && itemData.prodYear[2] != '.'_sym) {
            ACTL::i64 t;

            t << itemData.prodYear;

            t -= 25569;

            Papers::Date date = Papers::Date::FromUnixTime(t * 86400);

            itemData.prodYear.Clear();

            itemData.prodYear << date.getYear();
        }

        row[3]->IfString([&](const ACTL::String& string) {
            itemData.expDate = string;
        }).IfTime([&](const Papers::Time& time) {
            itemData.expDate << time.date;
        });

        if (itemData.expDate.getByteLength() > 3 && itemData.expDate[1] != '.'_sym && itemData.expDate[2] != '.'_sym) {
            ACTL::i64 t;

            t << itemData.expDate;

            t -= 25569;

            Papers::Date date = Papers::Date::FromUnixTime(t * 86400);

            itemData.expDate.Clear();

            itemData.expDate << date;
        }

        row[4]->GetString().Iterate([&](ACTL::Symbol symbol) {
            if (symbol != ' '_sym)
                itemData.invNumber.EmplaceBack(symbol);
        });

        row[7]->GetString().Iterate([&](ACTL::Symbol symbol) {
            if (symbol != ' '_sym)
                itemData.debit.EmplaceBack(symbol);
        });

        row[5]->GetString().Iterate([&](ACTL::Symbol symbol) {
            if (symbol != ' '_sym)
                itemData.credit.EmplaceBack(symbol);
        });

        itemData.cost = row[10]->GetString();

        FixCost(itemData.cost);

        itemData.norm = row[11]->GetString();

        itemData.group = row[6]->GetString();

        if (!CreateNewAct(itemData, docTempl, "АС"_str))
            throw 0;

        if (!CreateNewAct(itemData, docTempl2, "ТЕО"_str))
            throw 0;
    }
    catch (...) {
        ShowError("Не можу продовжити роботу:\n\nСталось щось дивне.");

        return false;
    }

    return true;
}

int main(int argc, char** argv) {
    appDir = argv[0];

    while (appDir && appDir.begin()[-1] != '\\' && appDir.begin()[-1] != '/')
        appDir.EraseBack();

    for (int i = 1; i < argc; i++) {
        ACTL::String arg = argv[i];

        if (arg == "-procAll"_str)
            procAll = true;
    }

    auto error = table.LoadXlsx(appDir + "Таблиця.xlsx"_str);

    switch (error) {
    case Papers::LoadError::NONE:
        break;
    case Papers::LoadError::INVALID_FILE:
        ShowError("Не можу продовжити роботу:\n\nФайл таблиці пошкоджено!");
        return 0;
    case Papers::LoadError::INVALID_PATH:
        ShowError("Не можу продовжити роботу:\n\nФайл таблиці не знайдено.");
        return 0;
    case Papers::LoadError::PAPERS_FAIL:
        ShowError("Не можу продовжити роботу:\n\nСталось щось дивне.");
        return 0;
    }

    if (!docTempl.Load(appDir + "Шаблон-АС.docx"_str)) {
        ShowError("Не можу продовжити роботу:\n\nНе можу відкрити файл шаблону АС!");

        return 0;
    }

    if (!docTempl2.Load(appDir + "Шаблон-ТЕО.docx"_str)) {
        ShowError("Не можу продовжити роботу:\n\nНе можу відкрити файл шаблону ТЕО!");

        return 0;
    }

    for (unsigned i = 1;; i++) {
        auto row = table.rows[i];

        if (!row)
            break;

        if (!ProcessRow(row))
            return 0;
    }

    ShowInfo("Успіх: Роботу завершено!");

    return 0;
}