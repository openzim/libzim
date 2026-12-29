/*
 * Copyright (C) 2021 Maneesh P M <manu.pm55@gmail.com>
 * Copyright (C) 2018-2021 Matthieu Gautier <mgautier@kymeria.fr>
 * Copyright (C) 2011 Emmanuel Engelhart <kelson@kiwix.org>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU  General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA 02110-1301, USA.
 */

#ifndef LIBZIM_WRITER_XAPIANINDEXER_H
#define LIBZIM_WRITER_XAPIANINDEXER_H

#include <zim/writer/item.h>

#include <unicode/locid.h>
#include <xapian.h>
#include <zim/blob.h>


namespace zim {
namespace writer {

class IndexTask;

enum class IndexingMode {
  TITLE,
  FULL
};

class XapianIndexer
{
 public:
  XapianIndexer(const std::string& indexPath, const std::string& language, IndexingMode mode, bool verbose);
  virtual ~XapianIndexer();
  std::string getIndexPath() { return indexPath; }
  void indexingPrelude();
  void indexingPostlude();
  bool is_empty() { return empty; }

  // False if the language selects the "none" stemmer of Xapian. Languages
  // that Xapian does not know are not detected here (Xapian::Stem throws).
  bool hasStemmer() const {
    return !stemmer_language.empty() && stemmer_language != "none";
  }

  void indexTitle(const std::string& path, const std::string& title, const std::string& targetPath = "");

 protected:
  Xapian::WritableDatabase writableDatabase;
  bool empty {true};
  std::string stemmer_language;
  Xapian::SimpleStopper stopper;
  std::string indexPath;
  std::string language;
  std::string stopwords;
  IndexingMode indexingMode;

 friend class zim::writer::IndexTask;
};

}
}

#endif  // LIBZIM_WRITER_XAPIANINDEXER_H
