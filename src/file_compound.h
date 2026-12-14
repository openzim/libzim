/*
 * Copyright (C) 2020-2021 Veloman Yunkan
 * Copyright (C) 2017-2021 Matthieu Gautier <mgautier@kymeria.fr>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * is provided AS IS, WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE, and
 * NON-INFRINGEMENT.  See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301 USA
 *
 */

#ifndef ZIM_FILE_COMPOUND_H_
#define ZIM_FILE_COMPOUND_H_

#include "file_part.h"
#include "zim_types.h"
#include "debug.h"
#include "config.h"

#include <map>
#include <memory>
#include <vector>

namespace zim {

struct Range {
  Range(const offset_t  min, const offset_t max)
    : min(min), max(max)
  {
      // ASSERT(min, <, max);
  }

  const offset_t min;
  const offset_t max;
};

class LIBZIM_PRIVATE_API FileCompound
{
  public:
    typedef std::shared_ptr<FilePart> FilePartPtr;
    typedef std::pair<Range, FilePartPtr> RangeAndPart;

  private: // types
    typedef std::vector<RangeAndPart> ImplType;

  public: // types
    typedef ImplType::const_iterator PartIterator;
    enum class MultiPartToken { Multi };

  public: // functions
    static std::shared_ptr<FileCompound> openSinglePieceOrSplitZimFile(const std::string& filename);
    explicit FileCompound(const std::string& filename);
    explicit FileCompound(const std::string& filename, MultiPartToken token);

#ifndef _WIN32
    explicit FileCompound(int fd);
    explicit FileCompound(FdInput fd);
    explicit FileCompound(const std::vector<FdInput>& fds);
#endif

    FileCompound(const FileCompound& ) = delete;
    void operator=(const FileCompound& ) = delete;

    PartIterator begin() const { return _impl.begin(); }
    PartIterator end() const   { return _impl.end(); }

    const std::string& filename() const { return _filename; }
    zsize_t fsize() const { return _fsize; };
    bool fail() const { return _impl.empty(); };
    bool is_multiPart() const { return _impl.size() > 1; };

    PartIterator locate(offset_t offset) const;

  private: // functions
    void addPart(FilePart* fpart);

  private: // data
    std::string _filename;
    zsize_t _fsize;
    ImplType _impl;
};


};


#endif //ZIM_FILE_COMPOUND_H_
