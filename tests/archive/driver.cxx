// file      : tests/archive/driver.cxx -*- C++ -*-
// license   : MIT; see accompanying LICENSE file

#include <libbutl/path.hxx>
#include <libbutl/timestamp.hxx>

#include <libbutl-archive/archive.hxx>

#include <iostream>

#undef NDEBUG
#include <cassert>

// Usage: driver <archive-file> <entry-archive-path> <entry-filesystem-path>
//
int
main (int argc, char* argv[])
{
  using namespace std;
  using namespace butl;

  assert (argc == 4);

  path ap (argv[1]);
  path eap (argv[2]);
  path efp (argv[3]);

  timestamp mt (system_clock::from_time_t (1)); // One second since epoch.

  try
  {
    archive_writer a (ap, true /* compress */);

    dir_path d (eap.directory ());
    if (!d.empty ())
      a.add_dir_entry (d, d, 0755, mt);

    a.add_file_entry (efp, true /* text */, eap, 0644, mt);

    a.close ().cancel ();
  }
  catch (const archive_error& e)
  {
    cerr << e.file.string () << ": " << e.description << endl;
    return 1;
  }
}
