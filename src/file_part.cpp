/*
 * Copyright (C) 2026 Veloman Yunkan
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

#include "file_part.h"

#ifndef _WIN32
#include "zim/tools.h"
#include <unistd.h>
#include <string.h>
#endif

namespace zim
{

FilePart::FilePart(const std::string& filename)
  : m_filename(filename)
  , m_fhandle(FS::openFile(filename))
  ,  m_offset(0)
  ,  m_size(m_fhandle.getSize())
{}

#ifndef _WIN32
FilePart::FilePart(int fd)
  : m_filename()
  , m_fhandle(dupFd(fd))
  , m_offset(0)
  , m_size(m_fhandle.getSize())
{}

FilePart::FilePart(FdInput fdInput)
  : m_filename()
  , m_fhandle(dupFd(fdInput.fd))
  , m_offset(fdInput.offset)
  , m_size(fdInput.size)
{}

int FilePart::dupFd(int fd)
{
  const int newFd = dup(fd);
  if (newFd == -1) {
    const std::string errorStr = strerror(errno);
    throw std::runtime_error(
      Formatter() << "Error duplicating file descriptor " << fd << ": " << errorStr
    );
  }
  return newFd;
}

#endif
} // namespace zim
