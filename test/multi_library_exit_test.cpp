/*
 * Software License Agreement (BSD License)
 *
 * Copyright (c) 2026, Open Source Robotics Foundation, Inc.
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
 *     * Neither the name of the copyright holder nor the names of its
 *       contributors may be used to endorse or promote products derived from
 *       this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#include <memory>
#include <string>

#include "class_loader/class_loader.hpp"
#include "class_loader/multi_library_class_loader.hpp"

#include "gtest/gtest.h"

#include "./base.hpp"

// Regression test: a ClassLoader destroyed during static destruction unloads its library, so
// class_loader's own static state must still exist then. Keep this a separate executable: the
// objects below have to be created before anything else in the process uses class_loader.

// Constructed before main(), so destroyed after anything class_loader creates in main().
std::shared_ptr<Base> g_dog;

TEST(ClassLoaderExitTest, loaderAndInstanceDestroyedAtExit) {
  // The two cases use different libraries: at exit, a library's own static objects unregister
  // its classes, after which unloading it from one loader would close it under the other.

  // A static loader, whose ClassLoader is destroyed (and unloads the library) at exit.
  static class_loader::MultiLibraryClassLoader static_loader(false);
  static_loader.loadLibrary(class_loader::systemLibraryFormat("class_loader_TestPlugins2"));

  // An instance that keeps its ClassLoader alive until g_dog is destroyed at exit.
  {
    class_loader::MultiLibraryClassLoader loader(false);
    loader.loadLibrary(class_loader::systemLibraryFormat("class_loader_TestPlugins1"));
    g_dog = loader.createInstance<Base>("Dog");
  }
  EXPECT_EQ("Bark", g_dog->saySomething());
}
