/*
 * Software License Agreement (BSD License)
 *
 * Copyright (c) 2012, Willow Garage, Inc.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above copyright
 *       notice, this list of conditions and the following disclaimer in the
 *       documentation and/or other materials provided with the distribution.
 *     * Neither the name of the copyright holders nor the names of its
 *       contributors may be used to endorse or promote products derived from
 *       this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef CLASS_LOADER__MULTI_LIBRARY_CLASS_LOADER_HPP_
#define CLASS_LOADER__MULTI_LIBRARY_CLASS_LOADER_HPP_

#include <algorithm>
#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// TODO(mikaelarguedas) remove this once console_bridge complies with this
// see https://github.com/ros/console_bridge/issues/55
#ifdef __clang__
# pragma clang diagnostic push
# pragma clang diagnostic ignored "-Wgnu-zero-variadic-macro-arguments"
#endif
#include "console_bridge/console.h"
#ifdef __clang__
# pragma clang diagnostic pop
#endif

#include "class_loader/class_loader.hpp"
#include "class_loader/visibility_control.hpp"

namespace class_loader
{

using LibraryPath = std::string;
using LibraryToClassLoaderMap = std::map<LibraryPath, class_loader::ClassLoader *>;
using ClassLoaderVector = std::vector<ClassLoader *>;

class MultiLibraryClassLoaderImpl;

/**
* @class MultiLibraryClassLoader
* @brief A ClassLoader that can bind more than one runtime library
*/
class CLASS_LOADER_PUBLIC MultiLibraryClassLoader
{
public:
  /**
   * @brief Constructor for the class
   *
   * @param enable_ondemand_loadunload - Flag indicates if classes are to be loaded/unloaded automatically as class_loader are created and destroyed
   */
  explicit MultiLibraryClassLoader(bool enable_ondemand_loadunload);

  /**
  * @brief Virtual destructor for class
  */
  virtual ~MultiLibraryClassLoader();

  /**
   * @brief Creates an instance of an object of given class name with ancestor class Base
   * This version does not look in a specific library for the factory, but rather the first open
   * library that defines the classs
   *
   * @param Base - polymorphic type indicating base class
   * @param class_name - the name of the concrete plugin class we want to instantiate
   * @param args - arguments for the constructor of the derived class (types defined
   * by InterfaceTraits of the Base class)
   * @return A std::shared_ptr<Base> to newly created plugin
   */
  template<class Base, class ... Args>
  requires InterfaceConstructible<Base, Args...>
  [[nodiscard]] std::shared_ptr<Base> createInstance(
    const std::string & class_name, Args &&... args)
  {
    CONSOLE_BRIDGE_logDebug(
      "class_loader::MultiLibraryClassLoader: "
      "Attempting to create instance of class type %s.",
      class_name.c_str());
    ClassLoader * loader = getClassLoaderForClass<Base>(class_name);
    if (nullptr == loader) {
      throw class_loader::CreateClassException(
              "MultiLibraryClassLoader: Could not create object of class type " +
              class_name +
              " as no factory exists for it. Make sure that the library exists and " +
              "was explicitly loaded through MultiLibraryClassLoader::loadLibrary()");
    }

    return keepLoaderAlive<Base>(
      loader, loader->createInstance<Base>(class_name, std::forward<Args>(args)...));
  }

  /**
   * @brief Creates an instance of an object of given class name with ancestor class Base
   * This version takes a specific library to make explicit the factory being used
   *
   * @param Base - polymorphic type indicating base class
   * @param class_name - the name of the concrete plugin class we want to instantiate
   * @param library_path - the library from which we want to create the plugin
   * @param args - arguments for the constructor of the derived class (types defined
   * by InterfaceTraits of the Base class)
   * @return A std::shared_ptr<Base> to newly created plugin
   */
  template<class Base, class ... Args>
  requires InterfaceConstructible<Base, Args...>
  [[nodiscard]] std::shared_ptr<Base> createInstance(
    const std::string & class_name, const std::string & library_path, Args &&... args)
  {
    ClassLoader * loader = getClassLoaderForLibrary(library_path);
    if (nullptr == loader) {
      throw class_loader::NoClassLoaderExistsException(
              "Could not create instance as there is no ClassLoader in "
              "MultiLibraryClassLoader bound to library " + library_path +
              " Ensure you called MultiLibraryClassLoader::loadLibrary()");
    }
    return keepLoaderAlive<Base>(
      loader, loader->createInstance<Base>(class_name, std::forward<Args>(args)...));
  }

  /// Creates an instance of an object of given class name with ancestor class Base
  /**
   * This version does not look in a specific library for the factory, but rather the first open
   * library that defines the class
   *
   * @param Base - polymorphic type indicating base class
   * @param class_name - the name of the concrete plugin class we want to instantiate
   * @param args - arguments for the constructor of the derived class (types defined
   * by InterfaceTraits of the Base class)
   * @return A unique pointer to newly created plugin
   */
  template<class Base, class ... Args>
  requires InterfaceConstructible<Base, Args...>
  [[nodiscard]] ClassLoader::UniquePtr<Base> createUniqueInstance(
    const std::string & class_name, Args &&... args)
  {
    CONSOLE_BRIDGE_logDebug(
      "class_loader::MultiLibraryClassLoader: Attempting to create instance of class type %s.",
      class_name.c_str());
    ClassLoader * loader = getClassLoaderForClass<Base>(class_name);
    if (nullptr == loader) {
      throw class_loader::CreateClassException(
              "MultiLibraryClassLoader: Could not create object of class type " + class_name +
              " as no factory exists for it. "
              "Make sure that the library exists and was explicitly loaded through "
              "MultiLibraryClassLoader::loadLibrary()");
    }
    return keepLoaderAlive<Base>(
      loader, loader->createUniqueInstance<Base>(class_name, std::forward<Args>(args)...));
  }

  /// Creates an instance of an object of given class name with ancestor class Base
  /**
   * This version takes a specific library to make explicit the factory being used
   *
   * @param Base - polymorphic type indicating base class
   * @param class_name - the name of the concrete plugin class we want to instantiate
   * @param library_path - the library from which we want to create the plugin
   * @param args - arguments for the constructor of the derived class (types defined
   * by InterfaceTraits of the Base class)
   * @return A unique pointer to newly created plugin
   */
  template<class Base, class ... Args>
  requires InterfaceConstructible<Base, Args...>
  [[nodiscard]] ClassLoader::UniquePtr<Base>
  createUniqueInstance(
    const std::string & class_name, const std::string & library_path,
    Args &&... args)
  {
    ClassLoader * loader = getClassLoaderForLibrary(library_path);
    if (nullptr == loader) {
      throw class_loader::NoClassLoaderExistsException(
              "Could not create instance as there is no ClassLoader in "
              "MultiLibraryClassLoader bound to library " + library_path +
              " Ensure you called MultiLibraryClassLoader::loadLibrary()");
    }
    return keepLoaderAlive<Base>(
      loader, loader->createUniqueInstance<Base>(class_name, std::forward<Args>(args)...));
  }

  /**
   * @brief Creates an instance of an object of given class name with ancestor class Base
   * This version does not look in a specific library for the factory, but rather the first open
   * library that defines the class
   * This version should not be used as the plugin system cannot do automated safe loading/unloadings
   *
   * @param Base - polymorphic type indicating base class
   * @param class_name - the name of the concrete plugin class we want to instantiate
   * @param args - arguments for the constructor of the derived class (types defined
   * by InterfaceTraits of the Base class)
   * @return An unmanaged Base* to newly created plugin
   * @deprecated Use createUniqueInstance() or createInstance().
   */
  template<class Base, class ... Args>
  requires InterfaceConstructible<Base, Args...>
  [[nodiscard]] [[deprecated(CLASS_LOADER_UNMANAGED_DEPRECATION)]]
  Base * createUnmanagedInstance(const std::string & class_name, Args &&... args)
  {
    ClassLoader * loader = getClassLoaderForClass<Base>(class_name);
    if (nullptr == loader) {
      throw class_loader::CreateClassException(
              "MultiLibraryClassLoader: Could not create class of type " + class_name);
    }
    // These overloads are deprecated themselves, don't warn about forwarding to ClassLoader's.
    CLASS_LOADER_SUPPRESS_DEPRECATION_BEGIN
    return loader->createUnmanagedInstance<Base>(class_name, std::forward<Args>(args)...);
    CLASS_LOADER_SUPPRESS_DEPRECATION_END
  }

  /**
   * @brief Creates an instance of an object of given class name with ancestor class Base
   * This version takes a specific library to make explicit the factory being used
   * This version should not be used as the plugin system cannot do automated safe loading/unloadings
   *
   * @param Base - polymorphic type indicating Base class
   * @param class_name - name of class for which we want to create instance
   * @param library_path - the fully qualified path to the runtime library
   * @param args - arguments for the constructor of the derived class (types defined
   * by InterfaceTraits of the Base class)
   */
  template<class Base, class ... Args>
  requires InterfaceConstructible<Base, Args...>
  [[nodiscard]] [[deprecated(CLASS_LOADER_UNMANAGED_DEPRECATION)]]
  Base * createUnmanagedInstance(
    const std::string & class_name, const std::string & library_path,
    Args &&... args)
  {
    ClassLoader * loader = getClassLoaderForLibrary(library_path);
    if (nullptr == loader) {
      throw class_loader::NoClassLoaderExistsException(
              "Could not create instance as there is no ClassLoader in MultiLibraryClassLoader "
              "bound to library " + library_path +
              " Ensure you called MultiLibraryClassLoader::loadLibrary()");
    }
    // These overloads are deprecated themselves, don't warn about forwarding to ClassLoader's.
    CLASS_LOADER_SUPPRESS_DEPRECATION_BEGIN
    return loader->createUnmanagedInstance<Base>(class_name, std::forward<Args>(args)...);
    CLASS_LOADER_SUPPRESS_DEPRECATION_END
  }

  /**
   * @brief Indicates if a class has been loaded and can be instantiated
   *
   * @param Base - polymorphic type indicating Base class
   * @param class_name - name of class that is be inquired about
   * @return true if loaded, false otherwise
   */
  template<class Base>
  [[nodiscard]] bool isClassAvailable(const std::string & class_name) const
  {
    std::vector<std::string> available_classes = getAvailableClasses<Base>();
    return std::ranges::find(available_classes, class_name) != available_classes.end();
  }

  /**
   * @brief Indicates if a library has been loaded into memory
   *
   * @param library_path - The full qualified path to the runtime library
   * @return true if library is loaded, false otherwise
   */
  [[nodiscard]] bool isLibraryAvailable(const std::string & library_path) const;

  /**
   * @brief Gets a list of all classes that are loaded by the class loader
   *
   * @param Base - polymorphic type indicating Base class
   * @return A vector<string> of the available classes
   */
  template<class Base>
  [[nodiscard]] std::vector<std::string> getAvailableClasses() const
  {
    std::vector<std::string> available_classes;
    for (auto & loader : getAllAvailableClassLoaders()) {
      std::vector<std::string> loader_classes = loader->getAvailableClasses<Base>();
      available_classes.insert(
        available_classes.end(), loader_classes.begin(), loader_classes.end());
    }
    return available_classes;
  }

  /**
   * @brief Gets a list of all classes loaded for a particular library
   *
   * @param Base - polymorphic type indicating Base class
   * @return A vector<string> of the available classes in the passed library
   */
  template<class Base>
  [[nodiscard]] std::vector<std::string> getAvailableClassesForLibrary(
    const std::string & library_path) const
  {
    const ClassLoader * loader = getClassLoaderForLibrary(library_path);
    if (nullptr == loader) {
      throw class_loader::NoClassLoaderExistsException(
              "There is no ClassLoader in MultiLibraryClassLoader bound to library " +
              library_path +
              " Ensure you called MultiLibraryClassLoader::loadLibrary()");
    }
    return loader->getAvailableClasses<Base>();
  }

  /**
   * @brief Gets a list of all libraries opened by this class loader
   *
   * @return A list of libraries opened by this class loader
   */
  [[nodiscard]] std::vector<std::string> getRegisteredLibraries() const;

  /**
   * @brief Loads a library into memory for this class loader
   *
   * @param library_path - the fully qualified path to the runtime library
   */
  void loadLibrary(const std::string & library_path);

  /**
   * @brief Unloads a library for this class loader
   *
   * @param library_path - the fully qualified path to the runtime library
   * @return The number of times more unloadLibrary() has to be called for it to be unbound from
   *   this MultiLibraryClassLoader
   */
  int unloadLibrary(const std::string & library_path);

private:
  std::shared_ptr<ClassLoader> getSharedClassLoader(const ClassLoader * loader) const;

  /// Makes the instance keep its ClassLoader alive, so it may outlive this MultiLibraryClassLoader.
  template<class Base>
  std::shared_ptr<Base> keepLoaderAlive(const ClassLoader * loader, std::shared_ptr<Base> obj) const
  {
    struct Holder  // Members are destroyed in reverse order: the instance before its loader.
    {
      std::shared_ptr<ClassLoader> loader;
      std::shared_ptr<Base> obj;
    };
    auto holder = std::make_shared<Holder>(Holder{getSharedClassLoader(loader), std::move(obj)});
    return std::shared_ptr<Base>(holder, holder->obj.get());
  }

  /// Makes the instance keep its ClassLoader alive, so it may outlive this MultiLibraryClassLoader.
  template<class Base>
  ClassLoader::UniquePtr<Base> keepLoaderAlive(
    const ClassLoader * loader, ClassLoader::UniquePtr<Base> obj) const
  {
    auto deleter = obj.get_deleter();
    return ClassLoader::UniquePtr<Base>(
      obj.release(),
      [deleter = std::move(deleter), keep_alive = getSharedClassLoader(loader)](Base * p) mutable {
        deleter(p);
        keep_alive.reset();  // unique_ptr::reset() keeps the deleter alive, so release here.
      });
  }

  /**
   * @brief Indicates if on-demand (lazy) load/unload is enabled so libraries are loaded/unloaded
   *
   *    automatically as needed
   * @return true if ondemand load and unload is active, otherwise false
   */
  bool isOnDemandLoadUnloadEnabled() const;

  /**
   * @brief Gets a handle to the class loader corresponding to a specific runtime library
   *
   * @param library_path - the library from which we want to create the plugin
   * @return A pointer to the ClassLoader*, == nullptr if not found
   */
  ClassLoader * getClassLoaderForLibrary(const std::string & library_path);
  const ClassLoader * getClassLoaderForLibrary(const std::string & library_path) const;

  /// Gets a handle to the class loader corresponding to a specific class.
  /**
   * @param class_name name of class for which we want to create instance.
   * @return A pointer to the ClassLoader, or NULL if not found.
   */
  template<typename Base>
  ClassLoader * getClassLoaderForClass(const std::string & class_name)
  {
    ClassLoaderVector loaders = getAllAvailableClassLoaders();
    for (ClassLoaderVector::iterator i = loaders.begin(); i != loaders.end(); ++i) {
      if (!(*i)->isLibraryLoaded()) {
        (*i)->loadLibrary();
      }
      if ((*i)->isClassAvailable<Base>(class_name)) {
        return *i;
      }
    }
    return nullptr;
  }

  /**
   * @brief Gets all class loaders loaded within scope
   *
   * @return vector with available ClassLoader pointers
   */
  ClassLoaderVector getAllAvailableClassLoaders() const;

  /**
   * @brief Destroys all ClassLoaders
   */
  void shutdownAllClassLoaders();

  std::unique_ptr<MultiLibraryClassLoaderImpl> impl_;
};


}  // namespace class_loader
#endif  // CLASS_LOADER__MULTI_LIBRARY_CLASS_LOADER_HPP_
