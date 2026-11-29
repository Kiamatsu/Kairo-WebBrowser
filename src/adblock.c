
#include "adblock.h"
#include <glib/gstdio.h>

/* AdBlock state */
static WebKitWebView *browser_view = NULL;
static WebKitUserContentManager *content_manager = NULL;
static WebKitUserContentFilterStore *filter_store = NULL;
static WebKitUserContentFilter *adblock_filter = NULL;
static GFile *rules_file = NULL;

static gboolean filter_ready = FALSE;
static gchar *pending_uri = NULL;


/* Load queued page */
static void start_pending_page(void)
{
    if (pending_uri != NULL)
    {
        webkit_web_view_load_uri(
            browser_view,
            pending_uri
        );

        g_clear_pointer(&pending_uri, g_free);
    }
    else
    {
        webkit_web_view_load_uri(
            browser_view,
            "about:blank"
        );
    }
}


/* Filter compilation callback */
static void filter_saved(
    GObject *source,
    GAsyncResult *result,
    gpointer data)
{
    GError *error = NULL;

    adblock_filter =
        webkit_user_content_filter_store_save_finish(
            WEBKIT_USER_CONTENT_FILTER_STORE(source),
            result,
            &error
        );

    if (adblock_filter == NULL)
    {
        g_printerr(
            "AdBlock error: %s\n",
            error ? error->message : "Unknown error"
        );

        g_clear_error(&error);
        g_clear_object(&rules_file);

        filter_ready = TRUE;
        start_pending_page();
        return;
    }

    webkit_user_content_manager_add_filter(
        content_manager,
        adblock_filter
    );

    g_print("MyBrowser AdBlock enabled!\n");

    g_clear_object(&rules_file);

    filter_ready = TRUE;
    start_pending_page();
}


/* Initialize AdBlock */
void adblock_init(
    WebKitWebView *webview,
    WebKitUserContentManager *manager
)
{
    gchar *store_path;
    gchar *rules_path;

    browser_view = webview;
    content_manager = manager;

    store_path = g_build_filename(
        g_get_user_config_dir(),
        "mybrowser",
        "filters",
        NULL
    );

    rules_path = g_build_filename(
        g_get_user_config_dir(),
        "mybrowser",
        "easylist.json",
        NULL
    );

    if (!g_file_test(rules_path, G_FILE_TEST_IS_REGULAR))
    {
        g_printerr(
            "EasyList not found: %s\n",
            rules_path
        );

        g_free(store_path);
        g_free(rules_path);

        filter_ready = TRUE;
        start_pending_page();
        return;
    }

    if (g_mkdir_with_parents(store_path, 0755) != 0)
    {
        g_printerr("Cannot create filter directory.\n");

        g_free(store_path);
        g_free(rules_path);

        filter_ready = TRUE;
        start_pending_page();
        return;
    }

    filter_store =
        webkit_user_content_filter_store_new(store_path);

    if (filter_store == NULL)
    {
        g_printerr("Cannot create filter store.\n");

        g_free(store_path);
        g_free(rules_path);

        filter_ready = TRUE;
        start_pending_page();
        return;
    }

    rules_file = g_file_new_for_path(rules_path);

    g_print("Compiling EasyList...\n");

    webkit_user_content_filter_store_save_from_file(
        filter_store,
        "easylist",
        rules_file,
        NULL,
        filter_saved,
        NULL
    );

    g_free(store_path);
    g_free(rules_path);
}


/* Navigate after filter is ready */
void adblock_load_uri(const gchar *uri)
{
    if (!filter_ready)
    {
        g_free(pending_uri);
        pending_uri = g_strdup(uri);

        g_print("Waiting for AdBlock...\n");
        return;
    }

    webkit_web_view_load_uri(
        browser_view,
        uri
    );
}

