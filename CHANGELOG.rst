^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
Changelog for package class_loader
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

3.1.0 (2026-12-09)
------------------
* Pass C strings to SharedLibrary in tests (`#259 <https://github.com/ros/class_loader/issues/259>`_)
  * Pass C strings to SharedLibrary in tests
  rcpputils is deprecating the std::string constructor of SharedLibrary.
  The const char * constructor works with both rcpputils and the built-in
  SharedLibrary on every platform.
  * Pass a C string to SharedLibrary in openLoadedLibraryAgain
  std::make_shared hid this call from GCC's deprecation warning, but MSVC
  reports it. Use the const char * constructor like the other call sites.
  ---------
* Unbind destroyed ClassLoaders from their library, fix ownership data races, add stress tests (`#247 <https://github.com/ros/class_loader/issues/247>`_)
  * Unbind a ClassLoader from its library when it is destroyed
  A ClassLoader destroyed while instances it created were still alive (in
  either mode), or after loadLibrary() was called more than once, never
  unloaded its library and stayed registered as an owner of the library's
  classes. The library then stayed loaded for the rest of the process,
  and a later ClassLoader allocated at the same address, even one for a
  different library, appeared to own those classes.
  Now the destructor always unbinds the loader from its library. If
  managed instances are still alive, it first opens another handle to
  the library for them, and the last of them closes it.
  * Fix data races on metaobject ownership and add stress tests
  isLibraryLoaded() and the allMetaObjectsFor*() helpers filtered
  metaobjects without holding the factory map lock, while other threads
  changed their owners or destroyed them under it, and createInstance()
  checked ownership after releasing it. ThreadSanitizer reported these
  races, and loading and unloading the same library on several threads
  could fail to find a class that was loaded.
  Check and filter under the lock, keeping the existing lock order.
  Add stress tests for loaders and MultiLibraryClassLoaders sharing
  libraries across threads, and for instances released on other threads
  while their loader is destroyed.
  * Keep orphaned instances' library open safely
  When a ClassLoader is destroyed while its instances are still alive,
  open the library again by its resolved path. If that fails, pin the
  library and still unbind the loader, so no dangling owner is left.
  Close the extra handle under the loader mutex, and catch everything
  in the destructor. Also hold the lock in
  getAllLibrariesUsedByClassLoader(), and group the lifetime tests.
  ---------
  Co-authored-by: Alejandro Hernandez Cordero <ahcorde@gmail.com>
* Never destroy class_loader's global state (`#245 <https://github.com/ros/class_loader/issues/245>`_)
  A ClassLoader or MultiLibraryClassLoader with static storage duration,
  such as a static pluginlib::ClassLoader, is usually created before
  class_loader's function-local static globals, so it is destroyed after
  them at exit. Its destructor then unloads its libraries using the
  already-destroyed library vector, factory maps and mutexes.
  Allocate the globals on first use and never destroy them. This also
  makes the MetaObjectGraveyardVector destructor workaround unnecessary.
  Fixes `#33 <https://github.com/ros/class_loader/issues/33>`_
  Co-authored-by: Alejandro Hernandez Cordero <ahcorde@gmail.com>
* Have MultiLibraryClassLoader instances keep their ClassLoader alive (`#244 <https://github.com/ros/class_loader/issues/244>`_)
  MultiLibraryClassLoader kept every ClassLoader it created in a
  process-wide static vector so loaders survived while their instances
  were alive. Loaders whose instances outlived the MultiLibraryClassLoader
  stayed there until process exit, and without on-demand unloading their
  libraries were never unloaded.
  Own the loaders per MultiLibraryClassLoader instead, and have each
  instance hold a shared_ptr to its ClassLoader. A loader now lives
  exactly as long as its MultiLibraryClassLoader or its last instance,
  and the static vector and its destruction-order workaround go away.
  Co-authored-by: Alejandro Hernandez Cordero <ahcorde@gmail.com>
* Use the iterator returned by map::erase (`#255 <https://github.com/ros/class_loader/issues/255>`_)
  C++11 map::erase returns the next iterator, so the copy-and-increment
  workaround is no longer needed.
* Make rcpputils optional (`#251 <https://github.com/ros/class_loader/issues/251>`_)
  * Only require console_bridge_vendor in ament builds
  console_bridge_vendor only builds console_bridge on platforms where it
  is not found otherwise, and makes it findable via environment hooks.
  Finding console_bridge_vendor does not influence which console_bridge
  is found, so builds without ament (CLASS_LOADER_IGNORE_AMENT) only need
  console_bridge itself, which is available from the usual package
  managers.
  * Make rcpputils optional
  rcpputils (and thereby rcutils) was only used for
  rcpputils::SharedLibrary and rcpputils::get_platform_library_name().
  The new CMake option CLASS_LOADER_USE_RCPPUTILS (default: ON, or OFF
  if CLASS_LOADER_IGNORE_AMENT is set) allows to use a minimal built-in
  replacement instead, so class_loader can be built without any ROS
  packages.
  The new header class_loader/shared_library.hpp selects the
  implementation. Without rcpputils, CLASS_LOADER_NO_RCPPUTILS is defined
  for the library and its users. With rcpputils, the exported symbols
  are unchanged.
  The public headers require C++20, which users previously only got
  through rcpputils, so declare it as an interface requirement of
  class_loader.
  Fixes `#211 <https://github.com/ros/class_loader/issues/211>`_
  * Fix install path of pkg-config file
  The file is configured into CMAKE_CURRENT_BINARY_DIR, which differs
  from CMAKE_BINARY_DIR if class_loader is built via add_subdirectory()
  or FetchContent.
  * Fix pkg-config file of builds without ament
  - The headers are installed into include/class_loader/class_loader, so
  add include/class_loader to the include path (as the CMake target
  does).
  - Require console_bridge instead of adding ${console_bridge_LIBRARIES},
  which is a CMake target name.
  - Set the version (from package.xml) and a description.
  - Add -DCLASS_LOADER_NO_RCPPUTILS if built without rcpputils.
  * Install CMake package configuration in builds without ament
  This provides the target class_loader::class_loader and
  class_loader_hide_library_symbols() as in ament builds. As in ament
  builds, any newer version is considered compatible.
  * Allow running the tests without ament
  Without ament, use GoogleTest from the system and a minimal replacement
  of ament_add_gtest(). It prepends the library directories to the
  library path, so that the tests do not pick up an installed
  class_loader.
  * CI: Test without rcpputils and without ROS
  - Add a configuration without rcpputils to the industrial_ci matrix.
  - Add a job that builds class_loader without ament on plain Ubuntu,
  runs its tests, and builds one of the tests against the installed
  library, using both the CMake package configuration and pkg-config.
  * Use CLASS_LOADER_IGNORE_AMENT to select ament or non-ament build
  find_package(rcpputils) also finds ament_cmake and sets
  ament_cmake_FOUND, so with CLASS_LOADER_IGNORE_AMENT=ON and rcpputils
  available (e.g., in a sourced ROS environment) the build silently used
  the ament code paths (ament_package(), ament_lint_auto tests). Check the
  option itself instead, and only look for ament_lint_auto in ament
  builds.
  * Link console_bridge's imported target in builds without ament
  ${console_bridge_LIBRARIES} may be a bare library name or a path on
  the build machine, which ends up in the installed
  class_loaderTargets.cmake. Link console_bridge::console_bridge (as in
  ament builds) if it exists, and only fall back to the variables for
  older console_bridge versions without an imported target.
  * Read version robustly, warn about pkg-config with rcpputils
  - Also accept attributes of the <version> tag in package.xml (e.g.,
  compatibility="..."), and fail if no version is found.
  - Warn when building without ament but with rcpputils, as the
  pkg-config file cannot provide the flags for rcpputils (which has no
  pkg-config file).
  * Improve ament_add_gtest() replacement for tests without ament
  - Parse all arguments of ament_add_gtest() and warn about the ignored
  ones, instead of passing them to add_executable() as sources.
  - Also prepend the directory of the built class_loader to the library
  path, so that the tests do not pick up an installed class_loader
  (e.g., via LD_LIBRARY_PATH of a sourced ROS environment).
  * Add tests for SharedLibrary
  Test loading and unloading a library without plugins, errors for
  nonexistent libraries and repeated unloading, and
  get_platform_library_name(). The tests run against the built-in
  implementation or rcpputils::SharedLibrary, depending on
  CLASS_LOADER_USE_RCPPUTILS.
  * CI: Use actions/checkout@v7
  Older versions are deprecated.
  * CI: Test builds without ROS also on macOS and Windows
  Run the standalone job on Ubuntu, macOS and Windows, with dependencies
  from apt, Homebrew or vcpkg. test/standalone now takes the runtime
  library paths from the targets and only builds the pkg-config variant
  if pkg-config is available (and not on Windows).
  * Document building without ROS
  Describe CLASS_LOADER_IGNORE_AMENT and CLASS_LOADER_USE_RCPPUTILS in
  the README, including the public CLASS_LOADER_NO_RCPPUTILS definition,
  and add a changelog entry.
  * Resolve the library path on macOS as rcutils does
  On macOS, the built-in SharedLibrary kept the path as passed, e.g., a
  bare file name found via DYLD_LIBRARY_PATH. pinLibrary() then could not
  find the library with dlopen(RTLD_NOLOAD), so it was unloaded while
  unmanaged instances still existed (crash in unmanaged_test on macOS).
  Find the loaded image with the same handle instead, as
  rcutils_load_shared_library() does.
  * Keep console_bridge's output handler alive until the class loaders are destroyed
  ~ClassLoader() logs through CONSOLE_BRIDGE_logDebug. ClassLoaders still held by
  MultiLibraryClassLoader live in the function-local static of
  getClassLoaderPtrVectorImpl() and are destroyed at exit. On macOS console_bridge's
  output handler (also a function-local static, with a mutex) can be destroyed before
  that, so the log call locks a destroyed mutex, throws std::system_error from a
  destructor and the process aborts on exit (e.g. every rqt exit).
  ClassLoaderDependency already constructs class_loader's own statics first so that
  they outlive class_loader_ptrs\_; construct console_bridge's output handler there too.
  Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
  (cherry picked from commit fe260adab9e7ffc5fbcec2cd8c632312c8cd9530)
  * Pin libraries on macOS without RTLD_NOLOAD
  dyld ignores RTLD_NODELETE if it is combined with RTLD_NOLOAD: dlopen()
  returns early for RTLD_NOLOAD, before setting the "leave mapped" bit
  (see dyld/DyldAPIs.cpp in dyld-1378). So pinLibrary() did not pin
  anything on macOS, and libraries were unloaded while unmanaged instances
  still existed (crash in unmanaged_test on macOS).
  On macOS, open the library without RTLD_NOLOAD. pinLibrary() is only
  called for already loaded libraries, so this only adds a reference,
  which is dropped again by dlclose().
  ---------
  Co-authored-by: Tobias Fischer <info@tobiasfischer.info>
  Co-authored-by: Claude Opus 5.5 <noreply@anthropic.com>
* Keep console_bridge's output handler alive until the class loaders are destroyed (`#252 <https://github.com/ros/class_loader/issues/252>`_)
  ~ClassLoader() logs through CONSOLE_BRIDGE_logDebug. ClassLoaders still held by
  MultiLibraryClassLoader live in the function-local static of
  getClassLoaderPtrVectorImpl() and are destroyed at exit. On macOS console_bridge's
  output handler (also a function-local static, with a mutex) can be destroyed before
  that, so the log call locks a destroyed mutex, throws std::system_error from a
  destructor and the process aborts on exit (e.g. every rqt exit).
  ClassLoaderDependency already constructs class_loader's own statics first so that
  they outlive class_loader_ptrs\_; construct console_bridge's output handler there too.
  Co-authored-by: Claude Opus 5.5 <noreply@anthropic.com>
* Construct the loader mutex before the static loader vector (`#253 <https://github.com/ros/class_loader/issues/253>`_)
  * Construct the loader mutex before the static loader vector
  impl::unloadLibrary() locks getLoaderMutex() first. ClassLoaderDependency
  only forces the other function-local statics to be constructed before
  the static ClassLoaderPtrVectorImpl, so when a MultiLibraryClassLoader is
  the first user of class_loader, the loader mutex is first used after that
  static was constructed and is destroyed before it. The vector's destructor
  then destroys a ClassLoader, which locks the destroyed mutex and aborts at
  exit with "recursive_mutex lock failed: Invalid argument".
  Construct it from getLoadedLibraryVectorMutex(), which the dependency
  already forces, and add a regression test that keeps a loader alive until
  static destruction.
  * Move getLoaderMutex above its first use instead of forward-declaring
  ---------
* Remove ROS 1 leftovers (`#250 <https://github.com/ros/class_loader/issues/250>`_)
* Keep libraries mapped while unmanaged instances may exist (`#243 <https://github.com/ros/class_loader/issues/243>`_)
* Fix external_load_test link error after project_options removal (`#249 <https://github.com/ros/class_loader/issues/249>`_)
* Apply sanitizers to the library and add a UBSan CI job (`#246 <https://github.com/ros/class_loader/issues/246>`_)
  The ENABLE_SANITIZER\_* options only instrumented the test executables:
  libclass_loader and the test plugins were built without -fsanitize, so
  AddressSanitizer and ThreadSanitizer couldn't see memory errors or races
  inside the library itself.
  Set the sanitizer options on the top-level directory before any target
  is defined, so the library, test plugins and tests are all instrumented.
  Directory options aren't exported, so the installed library's consumers
  are unaffected. UndefinedBehaviorSanitizer is made fatal so it fails the
  test instead of only printing a diagnostic, and gets its own CI job.
  enable_sanitizers() is kept for compatibility, since the file is
  installed.
* Test externally opened plugin libraries and the MultiLibraryClassLoader API (`#248 <https://github.com/ros/class_loader/issues/248>`_)
  Co-authored-by: Alejandro Hernandez Cordero <ahcorde@gmail.com>
* Deduplicate the shared_ptr and unique_ptr tests (`#241 <https://github.com/ros/class_loader/issues/241>`_)
  * Deduplicate the shared_ptr and unique_ptr tests
  utest.cpp and unique_ptr_test.cpp were copies of each other differing
  only in createInstance() vs createUniqueInstance(). Make the managed
  instance tests typed tests that run with both, and drop
  unique_ptr_test.cpp.
  The unmanaged instance tests move to their own executable:
  createUnmanagedInstance() disables on-demand unloading for the whole
  process, and utest.cpp's lazy-unload tests only passed because gtest
  happened to run them first.
  Fixes `#94 <https://github.com/ros/class_loader/issues/94>`_
  * Avoid a ternary after a template-id in InstanceTypeNames
  uncrustify 0.78.1 (uncrustify_vendor, Ubuntu) and 0.80.1 (EPEL, RHEL)
  disagree on the spacing of '?' after 'is_same_v<...>', so no spelling of
  the ternary passes both. Use if constexpr instead.
  ---------
* Don't use a destroyed ClassLoader when deleting its instances (`#240 <https://github.com/ros/class_loader/issues/240>`_)
  Deleters for managed instances captured the ClassLoader's `this`, so
  releasing an instance after its ClassLoader was destroyed was a
  heap-use-after-free. Have the deleters share a small context with the
  loader instead; the loader clears it on destruction, after which a
  deleter just deletes the object (the library is not unloaded while
  instances exist).
  Fixes the lifetime half of `#199 <https://github.com/ros/class_loader/issues/199>`_ without changing the API.
* Don't warn when deferring an on-demand unload (`#239 <https://github.com/ros/class_loader/issues/239>`_)
  With on-demand load/unload, unloading while instances are alive is
  expected: onPluginDeletion() unloads once the last instance is gone.
  Only warn in that mode if the ClassLoader itself is destroyed, since the
  deferred unload can no longer happen. Make the noWarningOnLazyLoad tests
  actually check for warnings.
  Fixes `#146 <https://github.com/ros/class_loader/issues/146>`_
* Fix isLibraryLoaded per-loader scope (`#233 <https://github.com/ros/class_loader/issues/233>`_)
* Return strings from test plugins instead of printing (`#237 <https://github.com/ros/class_loader/issues/237>`_)
  The test plugins' saySomething() printed an animal noise to stdout on every
  call. The stress tests call it from 500 threads each, producing ~5k lines of
  Meow/Bark/Quack per CI run. Return the string instead so the tests still call
  into the loaded plugin code without the console noise.
* Lower ASLR entropy on CI runners so ThreadSanitizer can run (`#238 <https://github.com/ros/class_loader/issues/238>`_)
  The Thread Sanitizer job aborts every TSan-instrumented test with
  "FATAL: ThreadSanitizer: encountered an incompatible memory layout but was
  unable to disable ASLR" because the ubuntu-latest runner kernel defaults to
  vm.mmap_rnd_bits=32. The industrial_ci container shares the host kernel, so
  lower the entropy on the host before running it.
* Contributors: Alejandro Hernández Cordero, Christoph Hertzberg, Dennis Lanov, Michael Carroll, Tobias Fischer

* Make rcpputils optional (new CMake option ``CLASS_LOADER_USE_RCPPUTILS``), so class_loader can be built without any ROS packages (`#251 <https://github.com/ros/class_loader/issues/251>`_)
* Builds without ament (``CLASS_LOADER_IGNORE_AMENT``): don't require console_bridge_vendor, fix the pkg-config file, install a CMake package configuration, and allow running the tests (`#251 <https://github.com/ros/class_loader/issues/251>`_)
* Contributors: Christoph Hertzberg

3.0.3 (2026-10-22)
------------------
* Include missing dependency in package.xml (`#235 <https://github.com/ros/class_loader/issues/235>`_)
* Contributors: Alejandro Hernández Cordero

3.0.2 (2026-09-04)
------------------
* Make loadLibrary()/unloadLibrary() safe against concurrent load and unload (`#234 <https://github.com/ros/class_loader/issues/234>`_)
* Contributors: Tamaki Nishino

3.0.1 (2026-07-09)
------------------
* concurrent accesses well-defined (`#231 <https://github.com/ros/class_loader//issues/231>`_)
* Cpp20 part3 (`#230 <https://github.com/ros/class_loader//issues/230>`_)
* Cpp20 part2 (`#229 <https://github.com/ros/class_loader//issues/229>`_)
* Include CPP20 and related changes (`#228 <https://github.com/ros/class_loader//issues/228>`_)
* Contributors: Alejandro Hernández Cordero

3.0.0 (2026-05-06)
------------------

2.9.4 (2026-04-15)
------------------

* Fix compiler error with clang (`#227 <https://github.com/ros/class_loader/issues/227>`_)
* Contributors: Alejandro Hernández Cordero

2.9.3 (2026-04-09)
------------------
* Remove ament_cmake_ros dependency (`#226 <https://github.com/ros/class_loader/issues/226>`_)
  The dependent ament_cmake_ros package transitively pulls in RMW-layer packages which is unnecessarily heavy to class_loader that is supposed to be an independent plugin loading library. This commit removes the ament_cmake_ros dependency and replaces with a plain ament_cmake with an explicit SHARED library type to keep the dependency minimal.
* Improvements (`#225 <https://github.com/ros/class_loader/issues/225>`_)
* Clean up tests (`#224 <https://github.com/ros/class_loader/issues/224>`_)
* Contributors: Alejandro Hernández Cordero, CY Chen

2.9.2 (2026-02-23)
------------------
* Add support for passing arguments to constructors (`#223 <https://github.com/ros/class_loader//issues/223>`_)
* Contributors: pum1k

2.9.1 (2025-10-17)
------------------
* Thread and Address Sanitizer CI (`#198 <https://github.com/ros/class_loader/issues/198>`_)
* Update cmake requirement
* Contributors: Tyler Weaver, mosfet80

2.9.0 (2025-04-25)
------------------
* Remove CODEOWNERS and mirror-rolling-to-main workflow (`#215 <https://github.com/ros/class_loader/issues/215>`_)
* Contributors: Alejandro Hernández Cordero

2.8.0 (2024-04-26)
------------------

2.7.0 (2023-12-26)
------------------
* Remove all uses of ament_target_dependencies. (`#210 <https://github.com/ros/class_loader/issues/210>`_)
* Update to C++17 (`#209 <https://github.com/ros/class_loader/issues/209>`_)
* Contributors: Chris Lalancette

2.6.0 (2023-04-28)
------------------

2.5.0 (2023-02-13)
------------------
* make sanitizer happy (`#205 <https://github.com/ros/class_loader/issues/205>`_)
* [rolling] Update maintainers - 2022-11-07 (`#206 <https://github.com/ros/class_loader/issues/206>`_)
* Contributors: Audrow Nash, Chen Lihui

2.4.0 (2022-11-02)
------------------
* Remove appveyor configuration. (`#204 <https://github.com/ros/class_loader/issues/204>`_)
* Just fix a typo in a comment. (`#203 <https://github.com/ros/class_loader/issues/203>`_)
* make the meta-object alive in the lifecycle of the registered plugin (`#201 <https://github.com/ros/class_loader/issues/201>`_)
* Contributors: Chen Lihui, Chris Lalancette

2.3.1 (2022-09-13)
------------------
* Mirror rolling to ros2
* Contributors: Audrow Nash

2.3.0 (2022-05-10)
------------------

2.2.0 (2022-01-14)
------------------
* Install includes to include/ (`#191 <https://github.com/ros/class_loader/issues/191>`_)
* Fix include order for cpplint (`#192 <https://github.com/ros/class_loader/issues/192>`_)
* Update maintainers to Geoffrey Biggs and Michael Carroll (`#190 <https://github.com/ros/class_loader/issues/190>`_)
* Fix spelling mistake (`#184 <https://github.com/ros/class_loader/issues/184>`_)
* Contributors: Audrow Nash, David V. Lu!!, Jacob Perron, Shane Loretz

2.1.2 (2021-04-12)
------------------
* Remove travis. (`#182 <https://github.com/ros/class_loader/issues/182>`_)
* Contributors: Chris Lalancette

2.1.1 (2021-04-06)
------------------
* Change index.ros.org -> docs.ros.org. (`#181 <https://github.com/ros/class_loader/issues/181>`_)
* Contributors: Chris Lalancette

2.1.0 (2021-03-18)
------------------
* Fix ternary null check found by clang static analysis (`#176 <https://github.com/ros/class_loader/issues/176>`_)
* Update QD to QL 1 (`#177 <https://github.com/ros/class_loader/issues/177>`_)
* Updated console_bridge QL in QD
* Update package maintainers. (`#169 <https://github.com/ros/class_loader/issues/169>`_)
* enable building a static library (`#163 <https://github.com/ros/class_loader/issues/163>`_)
* Update Quality Declaration to reflect QL 2 (`#160 <https://github.com/ros/class_loader/issues/160>`_).
* Increase coverage with a graveyard behavior test and unmanaged instance test (`#159 <https://github.com/ros/class_loader/issues/159>`_)
* Add Security Vulnerability Policy pointing to REP-2006. (`#157 <https://github.com/ros/class_loader/issues/157>`_)
* Clean up and improve documentation (`#156 <https://github.com/ros/class_loader/issues/156>`_)
* Contributors: Alejandro Hernández Cordero, Chris Lalancette, Dirk Thomas, Michel Hidalgo, Stephen Brawner, ahcorde, brawner

2.0.1 (2020-05-26)
------------------
* Added QD to doxygen related pages (`#155 <https://github.com/ros/class_loader/issues/155>`_)
* Updated class_loader QD (`#152 <https://github.com/ros/class_loader/issues/152>`_)
* fix copy and paste error (`#154 <https://github.com/ros/class_loader/issues/154>`_)
* Fixed warning (`#151 <https://github.com/ros/class_loader/issues/151>`_)
* Increased code coverage (`#141 <https://github.com/ros/class_loader/issues/141>`_)
* Added Doxyfile (`#148 <https://github.com/ros/class_loader/issues/148>`_)
* Added quality declaration draft (`#142 <https://github.com/ros/class_loader/issues/142>`_)
* Contributors: Alejandro Hernández Cordero, Tully Foote

2.0.0 (2020-04-25)
------------------
* Export CMake targets in a addition to include directories / libraries. (`#147 <https://github.com/ros/class_loader/issues/147>`_)
* Fixed references to poco in error strings. (`#144 <https://github.com/ros/class_loader/issues/144>`_)
* Removed poco dependency. Shared library management is now provided by rcpputils. (`#139 <https://github.com/ros/class_loader/issues/139>`_)
* Add missing LICENSE file, matching 3-clause BSD (`#137 <https://github.com/ros/class_loader/issues/137>`_)
* Code style change: wrap after open parenthesis if not in one line (`#138 <https://github.com/ros/class_loader/issues/138>`_)
* Fix Travis on macOS. (`#135 <https://github.com/ros/class_loader/issues/135>`_)
* Use .empty() to check for an empty string. (`#132 <https://github.com/ros/class_loader/issues/132>`_)
* Contributors: Alejandro Hernández Cordero, Chris Lalancette, Dirk Thomas, Jorge Perez

1.4.0 (2019-09-18)
------------------
* Fixed setting AbstractMetaObjectBase base class typeid. (`#127 <https://github.com/nuclearsandwich/class_loader/issues/127>`_)
* Corrected export of class_loader library. (`#129 <https://github.com/nuclearsandwich/class_loader/issues/129>`_)
* Reduced the number of threads spun up in stress test. (`#128 <https://github.com/nuclearsandwich/class_loader/issues/128>`_)
* Contributors: Emerson Knapp, Shane Loretz, bpwilcox

1.3.1 (2019-05-08)
------------------
* Using ament_target_dependencies when possible (`#124 <https://github.com/ros/class_loader/issues/124>`_)
* Contributors: ivanpauno

1.3.0 (2019-04-12)
------------------
* Updated test configuration to check copyright of files where possible. (`#123 <https://github.com/ros/class_loader/issues/123>`_)
* Updated to use ament_target_dependencies where possible. (`#121 <https://github.com/ros/class_loader/issues/121>`_)
* Contributors: ivanpauno, jpsamper2009

1.2.0 (2018-11-16)
------------------
* Updated maintainer to Steven! Ragnarok the maintainer (`#107 <https://github.com/ros/class_loader/issues/107>`_)
* Added free impl\_ in AbstractMetaObjectBase destructor (`#103 <https://github.com/ros/class_loader/issues/103>`_)
* Overhauled CI.u (`#106 <https://github.com/ros/class_loader/issues/106>`_)
* Fixed spacing to comply with uncrusity 0.67 (`#99 <https://github.com/ros/class_loader/issues/99>`_)
* Updated to use console_bridge_vendor (`#98 <https://github.com/ros/class_loader/issues/98>`_)
* Contributors: Chris Ye, Mikael Arguedas

0.3.2 (2015-04-22)
------------------
* Fixed wrong handling of false statement (pkg-config was not installed)
* Make catkin optional again
* Contributors: Esteve Fernandez, Janosch Machowinski, Matthias Goldhoorn

0.3.1 (2014-12-23)
------------------
* Depend on boost
* Use FindPoco.cmake from ros/cmake_modules
*  Honor BUILD_SHARED_LIBS and do not force building shared libraries.
* Contributors: Esteve Fernandez, Gary Servin, Scott K Logan

0.3.0 (2014-06-25)
------------------
* Use system-provided console-bridge
* Contributors: Esteve Fernandez

0.2.5 (2014-03-04)
------------------
* Changed format of debug messages so that rosconsole_bridge can correctly parse the prefix
* Improved debug output

0.2.4 (2014-02-12)
------------------
* fix race condition with multi threaded library loading (`#16 <https://github.com/ros/class_loader/issues/16>`_)

0.2.3 (2013-08-21)
------------------
* fix missing class name in logWarn output

0.2.2 (2013-07-14)
------------------
* check for CATKIN_ENABLE_TESTING (`#10 <https://github.com/ros/class_loader/issues/10>`_)
* fix find Poco to return full lib path (`#8 <https://github.com/ros/class_loader/issues/8>`_)
* add missing runtime destination for library under Windows
* add Boosst component system

0.2.1 (2013-06-06)
------------------
* improve check for Poco foundation and headers (`#7 <https://github.com/ros/class_loader/issues/7>`_)

0.2.0 (2013-03-13)
------------------
* use find_package for Poco/dl instead to make it work on other platforms
* update Poco cmake file to include libdl on non-windows systems
* No longer CATKIN_DEPEND on console_bridge

0.1.27 (2013-01-25)
-------------------
* change warning message for managed/unmanaged instance mixture in lazy loading mode

0.1.26 (2013-01-17)
-------------------
* fix all instances marked as unmanaged

0.1.25 (2013-01-16)
-------------------
* fix redundant destructor definition being pulled into plugin library for metaobjects instead of being contained with libclass_loader.so

0.1.24 (2013-01-14 15:27)
-------------------------
* fix syntax error for logInform

0.1.23 (2013-01-14 15:23)
-------------------------
* downgrade some warning messages to be info/debug

0.1.22 (2013-01-14 15:01)
-------------------------
* add safety checks for mixing of managed/unmanaged mixing as well as pointer equivalency check between graveyard and newly created metaobjects

0.1.21 (2013-01-13)
-------------------
* fix compile issue on OSX in dependent packages (`#3 <https://github.com/ros/class_loader/issues/3>`_)
* add more debug information

0.1.20 (2012-12-21 16:04)
-------------------------
* first public release for Groovy
