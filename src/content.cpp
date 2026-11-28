#include "content_data.h"

size_t contentCount() { return generatedContentCount; }

const ContentItem& contentAt(size_t index) {
    return generatedContent[index % generatedContentCount];
}
