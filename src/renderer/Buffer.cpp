#include "Buffer.hpp"

#if defined(__ANDROID__)
#include <GLES3/gl3.h>
#endif

using namespace geode::prelude;

Buffer::~Buffer() {
#if defined(__ANDROID__)
    delete[] mappedData;
#else
    if (shouldMap) {
        bindAs(GL_ARRAY_BUFFER);
        glUnmapBuffer(GL_ARRAY_BUFFER);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    } else
        delete[] mappedData;
#endif
    glDeleteBuffers(1, &id);
}

void Buffer::read(void* data, usize size, usize offset) {
    assert(data != nullptr);
    assert((offset + size) <= this->size);

    i32 previouslyBoundBuffer;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previouslyBoundBuffer);

    glBindBuffer(GL_ARRAY_BUFFER, id);
#if defined(__ANDROID__)
    void* mapped = glMapBufferRange(GL_ARRAY_BUFFER, offset, size, GL_MAP_READ_BIT);
    if (mapped) {
        memcpy(data, mapped, size);
        glUnmapBuffer(GL_ARRAY_BUFFER);
    }
#else
    glGetBufferSubData(GL_ARRAY_BUFFER, offset, size, data);
#endif

    glBindBuffer(GL_ARRAY_BUFFER, previouslyBoundBuffer);
}

void Buffer::write(void* data, usize size, usize offset) {
    assert(data != nullptr);
    assert((offset + size) <= this->size);

    i32 previouslyBoundBuffer;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previouslyBoundBuffer);

    glBindBuffer(GL_ARRAY_BUFFER, id);
    glBufferSubData(GL_ARRAY_BUFFER, offset, size, data);

    glBindBuffer(GL_ARRAY_BUFFER, previouslyBoundBuffer);
}

void* Buffer::map(i32 type) {
    if (mappedData) return nullptr;

#if defined(__ANDROID__)
    mappedData = new u8[size];
#else
    if (shouldMap) {
        bindAs(GL_ARRAY_BUFFER);
        mappedData = (u8*)glMapBuffer(GL_ARRAY_BUFFER, type);
    } else {
        mappedData = new u8[size];
    }
#endif
    return mappedData;
}

void Buffer::unmap() {
    if (!mappedData) return;

#if defined(__ANDROID__)
    delete[] mappedData;
#else
    if (shouldMap) {
        bindAs(GL_ARRAY_BUFFER);
        glUnmapBuffer(GL_ARRAY_BUFFER);
    } else {
        delete[] mappedData;
    }
#endif
    mappedData = nullptr;
}

void Buffer::flush(usize offset, usize size) {
    if (!mappedData) return;

#if defined(__ANDROID__)
    write(mappedData + offset, size, offset);
#else
    if (shouldMap) {
        bindAs(GL_ARRAY_BUFFER);
        glFlushMappedBufferRange(GL_ARRAY_BUFFER, offset, size);
    } else {
        write(mappedData + offset, size, offset);
    }
#endif
}

UPtr<Buffer> Buffer::create(const char* name, usize size, GLenum usage) {
    u32 buffer;
    glGenBuffers(1, &buffer);

#if !defined(__ANDROID__)
    glObjectLabel(GL_BUFFER, buffer, strlen(name), name);
#endif

    i32 previouslyBoundBuffer;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previouslyBoundBuffer);

    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferData(GL_ARRAY_BUFFER, size, NULL, usage);

    glBindBuffer(GL_ARRAY_BUFFER, previouslyBoundBuffer);

    auto ret = std::make_unique<Buffer>();
    ret->name = name;
    ret->id = buffer;
    ret->size = size;
    ret->shouldMap = false;//Mod::get()->getSettingValue<bool>("use_mapped_buffers");

    return ret;
}