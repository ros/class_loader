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

#include <dlfcn.h>

#include <string>

#include "class_loader/class_loader.hpp"

#include "gtest/gtest.h"

#include "./base.hpp"

// Regression test: a plugin library that stays mapped after its ClassLoader unloads it destroys
// its registration objects at exit, so class_loader's own static state must still exist then.
// Keep this a separate executable: the ClassLoader below has to be the first user of
// class_loader, as in a component container whose first component library cannot be unloaded.

TEST(ClassLoaderExitTest, libraryMappedAfterUnload) {
  const std::string library = class_loader::systemLibraryFormat("class_loader_TestPlugins1");
  {
    class_loader::ClassLoader loader(library);
    EXPECT_TRUE(loader.isClassAvailable<Base>("Dog"));

    // Keep the library mapped past the unload below, as a library with unique symbols
    // (STB_GNU_UNIQUE) is. RTLD_NOLOAD finds the loaded library without running its initializers.
    ASSERT_NE(nullptr, dlopen(library.c_str(), RTLD_LAZY | RTLD_NOLOAD | RTLD_NODELETE));
  }
  EXPECT_NE(nullptr, dlopen(library.c_str(), RTLD_LAZY | RTLD_NOLOAD));
}
