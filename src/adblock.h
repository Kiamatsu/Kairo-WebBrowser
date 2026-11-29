
#ifndef ADBLOCK_H
#define ADBLOCK_H

#include <webkit2/webkit2.h>

void adblock_init(
    WebKitWebView *webview,
    WebKitUserContentManager *manager
);

void adblock_load_uri(const gchar *uri);

#endif

