// file      : libbutl-archive/archive.hxx -*- C++ -*-
// license   : MIT; see accompanying LICENSE file

#pragma once

#include <memory>    // std::unique_ptr
#include <stdexcept> // std::runtime_error

#include <libbutl/path.hxx>
#include <libbutl/optional.hxx>
#include <libbutl/fdstream.hxx>
#include <libbutl/timestamp.hxx>
#include <libbutl/filesystem.hxx>

#include <libbutl-archive/export.hxx>

extern "C"
{
  struct archive;
}

namespace butl
{
  // Note that the file path may refer to the archive or to entry, and, in the
  // latter case, it can be the filesystem path or archive path.
  //
  class LIBBUTL_ARCHIVE_SYMEXPORT archive_error: public std::runtime_error
  {
  public:
    archive_error (path file, std::string description);

    // Derive the description from (opional) 'what' (e.g., "unable to set gzip
    // filter") and 'why' extracted from the archive object by calling
    // archive_error_string().
    //
    archive_error (path file, archive*, const char* what);

    path file;
    std::string description;
  };

  // Write a ustar .tar or .tar.gz archive, the latter with maximum
  // compression (level 9).
  //
  // With some care this writer can produce a reproducible/stable archive.
  // Specifically, you would want:
  //
  // - Write entries in the same order (e.g., sorted).
  // - Specify stable mtime for the entires (e.g., git commit date).
  // - Specify the text mode for appropriate entries so that CRLF is
  //   translated to LF on Windows (e.g., based on .gitattributes).
  //
  // Regarding sorting, you should do it case-sensitively, even on Windows,
  // for cross-platform reproducibility. Note also that on case-insensitive
  // filesystems (e.g., Windows), different case spellings of the same path
  // will result in different archives so care must be taken to somehow ensure
  // consistent spelling.
  //
  class LIBBUTL_ARCHIVE_SYMEXPORT archive_writer
  {
  public:
    // Throw std::bad_alloc if unable to allocate memory and archive_error for
    // all other errors (including IO).
    //
    archive_writer (path file, bool compress);

    // Add a file to the archive. It must exist on the filesystem and be a
    // regular file. The archive path must be relative. If text is true, open
    // the file in text mode and binary otherwise. If mtime is absent, then it
    // will be queried from the filesystem.
    //
    // Throw std::bad_alloc if unable to allocate memory and archive_error for
    // all other errors (including IO).
    //
    void
    add_file_entry (const path& filesystem_path,
                    bool text,
                    const path& archive_path,
                    unsigned short mode,
                    optional<timestamp> mtime);

    // As above but with the archive path already converted to the POSIX
    // representation and passed as a string.
    //
    void
    add_file_entry (const path& filesystem_path,
                    bool text,
                    const std::string& archive_posix_path,
                    unsigned short mode,
                    optional<timestamp> mtime);

    // Add a directory to the archive. Unless mtime is specified, it must
    // exist on the filesystem and be a directory (otherwise, filesystem_path
    // is not used and can be empty). The archive path must be relative. If
    // mtime is absent, then it will be queried from the filesystem.
    //
    // Note that one can add a file entry within a directory without adding
    // the directory entry. However, common tar implementations (GNU, BSD)
    // first add the direcory entry before adding any files that reside
    // inside.
    //
    // Throw std::bad_alloc if unable to allocate memory and archive_error for
    // all other errors (including IO).
    //
    void
    add_dir_entry (const dir_path& filesystem_path,
                   const dir_path& archive_path,
                   unsigned short mode,
                   optional<timestamp> mtime);

    // As above but with the archive path already converted to the POSIX
    // representation and passed as a string. Note that traditionally a
    // directory entry includes a trailing slash.
    //
    void
    add_dir_entry (const dir_path& filesystem_path,
                   const std::string& archive_posix_path,
                   unsigned short mode,
                   optional<timestamp> mtime);

    // Throw archive_error if unable to close the archive stream.
    //
    auto_rmfile
    close ();

    // Not copyable/movable.
    //
    archive_writer (archive_writer&&) = delete;
    archive_writer (const archive_writer&) = delete;
    archive_writer& operator= (archive_writer&&) = delete;
    archive_writer& operator= (const archive_writer&) = delete;

    ~archive_writer ();

  private:
    struct archive_deleter
    {
      void operator() (archive*);
    };

    static std::streamsize
    write_callback (archive*, void* data, const void* buf, size_t size);

    // Note that we want this specific destruction order.
    //
    auto_rmfile file_;
    auto_fd fd_;
    std::unique_ptr<archive, archive_deleter> archive_;
  };
}
