#pragma once
#include <juce_core/juce_core.h>
#if JUCE_LINUX
#include <dlfcn.h>
#endif

namespace jnsc::juce_interface {
/**
 * @brief Utility functions for accessing plugin resources.
 */

/**
 * @brief Get resource file path within the plugin bundle
 * @param relativePath Relative path within Resources folder (e.g., "logos/jonssonic_logo.svg")
 * @return juce::File pointing to the resource
 */
inline juce::File getResourceFile(const juce::String& relativePath) {
#if JUCE_MAC
    return juce::File::getSpecialLocation(juce::File::currentApplicationFile)
        .getChildFile("Contents/Resources/")
        .getChildFile(relativePath);
#elif JUCE_LINUX
    Dl_info moduleInfo {};
    if (dladdr(reinterpret_cast<const void*>(&getResourceFile), &moduleInfo) != 0 && moduleInfo.dli_fname != nullptr) {
        auto moduleFile = juce::File(juce::String::fromUTF8(moduleInfo.dli_fname));
        auto moduleDirectory = moduleFile.getParentDirectory();
        auto bundleContents = moduleDirectory.getParentDirectory();
        if (moduleDirectory.getFileName().endsWith("-linux"))
            return bundleContents.getChildFile("Resources").getChildFile(relativePath);
        return moduleDirectory.getChildFile("Resources").getChildFile(relativePath);
    }
    return {};
#elif JUCE_WINDOWS
    auto exeDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
    juce::File vst3Bundle = exeDir.getParentDirectory().getParentDirectory();
    if (vst3Bundle.getFileName().endsWithIgnoreCase(".vst3")) {
        return vst3Bundle.getChildFile("Resources").getChildFile(relativePath);
    } else {
        return exeDir.getChildFile("Resources").getChildFile(relativePath);
    }
#else
    // Fallback: try next to the executable
    return juce::File::getSpecialLocation(juce::File::currentExecutableFile)
        .getParentDirectory()
        .getChildFile("Resources/")
        .getChildFile(relativePath);
#endif
}
} // namespace jnsc::juce_interface
