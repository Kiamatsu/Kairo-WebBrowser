
#include <gtk/gtk.h>
#include <webkit2/webkit2.h>
#include <string.h>
#include "adblock.h"

/* =====================================
   GLOBAL VARIABLES
   ===================================== */

static GtkWidget *webview;
static GtkWidget *address_bar;

static WebKitUserContentManager *content_manager;

static double zoom_level = 1.0;


/* =====================================
   NAVIGATION
   ===================================== */

static void navigate(GtkWidget *widget, gpointer data)
{
    const gchar *url =
        gtk_entry_get_text(GTK_ENTRY(address_bar));

    gchar *full_url;

    if (g_str_has_prefix(url, "http://") ||
        g_str_has_prefix(url, "https://") ||
        g_str_has_prefix(url, "file://") ||
        g_str_has_prefix(url, "about:"))
    {
        full_url = g_strdup(url);
    }
    else
    {
        full_url = g_strdup_printf("https://%s", url);
    }

    adblock_load_uri(full_url);

    g_free(full_url);
}


/* Back */
static void go_back(GtkWidget *widget, gpointer data)
{
    webkit_web_view_go_back(
        WEBKIT_WEB_VIEW(webview)
    );
}


/* Forward */
static void go_forward(GtkWidget *widget, gpointer data)
{
    webkit_web_view_go_forward(
        WEBKIT_WEB_VIEW(webview)
    );
}


/* Reload */
static void reload_page(GtkWidget *widget, gpointer data)
{
    webkit_web_view_reload(
        WEBKIT_WEB_VIEW(webview)
    );
}


/* =====================================
   ZOOM
   ===================================== */

static gboolean handle_scroll(
    GtkWidget *widget,
    GdkEventScroll *event,
    gpointer data)
{
    if (!(event->state & GDK_CONTROL_MASK))
        return FALSE;

    double delta_y = 0;

    if (event->direction == GDK_SCROLL_UP)
        delta_y = -1;

    else if (event->direction == GDK_SCROLL_DOWN)
        delta_y = 1;

    else if (event->direction == GDK_SCROLL_SMOOTH)
    {
        double delta_x;

        gdk_event_get_scroll_deltas(
            (GdkEvent *)event,
            &delta_x,
            &delta_y
        );
    }

    if (delta_y == 0)
        return FALSE;

    zoom_level += (delta_y > 0) ? -0.1 : 0.1;

    if (zoom_level < 0.3)
        zoom_level = 0.3;

    if (zoom_level > 3.0)
        zoom_level = 3.0;

    webkit_web_view_set_zoom_level(
        WEBKIT_WEB_VIEW(webview),
        zoom_level
    );

    return TRUE;
}


/* =====================================
   ADDRESS BAR
   ===================================== */

static void update_address(
    GtkWidget *widget,
    GParamSpec *pspec,
    gpointer data)
{
    const gchar *uri =
        webkit_web_view_get_uri(
            WEBKIT_WEB_VIEW(webview)
        );

    if (uri != NULL)
    {
        gtk_entry_set_text(
            GTK_ENTRY(address_bar),
            uri
        );
    }
}


/* =====================================
   MAIN WINDOW
   ===================================== */

static void activate(
    GtkApplication *app,
    gpointer data)
{
    GtkWidget *window;
    GtkWidget *toolbar;
    GtkWidget *main_box;

    GtkWidget *back_button;
    GtkWidget *forward_button;
    GtkWidget *reload_button;
    GtkWidget *go_button;


    /* Window */
    window = gtk_application_window_new(app);

    gtk_window_set_title(
        GTK_WINDOW(window),
        "Kairo"
    );

    gtk_window_set_default_size(
        GTK_WINDOW(window),
        800,
        600
    );


    /* Layout */
    main_box = gtk_box_new(
        GTK_ORIENTATION_VERTICAL,
        0
    );

    toolbar = gtk_box_new(
        GTK_ORIENTATION_HORIZONTAL,
        5
    );


    /* Buttons */
    back_button = gtk_button_new();
    forward_button = gtk_button_new();
    reload_button = gtk_button_new();
    go_button = gtk_button_new();

    /* Back icon */
   gtk_button_set_image(GTK_BUTTON(back_button),
    gtk_image_new_from_icon_name("go-previous", GTK_ICON_SIZE_LARGE_TOOLBAR));

gtk_button_set_image(GTK_BUTTON(forward_button),
    gtk_image_new_from_icon_name("go-next", GTK_ICON_SIZE_LARGE_TOOLBAR));


    /* Reload icon */
    gtk_button_set_image(
        GTK_BUTTON(reload_button),
        gtk_image_new_from_icon_name(
            "view-refresh",
            GTK_ICON_SIZE_BUTTON
        )
    );


    /* Go icon */
    gtk_button_set_image(
        GTK_BUTTON(go_button),
        gtk_image_new_from_icon_name(
            "go-jump",
            GTK_ICON_SIZE_BUTTON
        )
    );


    /* Address bar */
    address_bar = gtk_entry_new();

    gtk_entry_set_placeholder_text(
        GTK_ENTRY(address_bar),
        "Enter address..."
    );


    /* Toolbar layout */
    gtk_box_pack_start(
        GTK_BOX(toolbar),
        back_button,
        FALSE, FALSE, 2
    );

    gtk_box_pack_start(
        GTK_BOX(toolbar),
        forward_button,
        FALSE, FALSE, 2
    );

    gtk_box_pack_start(
        GTK_BOX(toolbar),
        reload_button,
        FALSE, FALSE, 2
    );

    gtk_box_pack_start(
        GTK_BOX(toolbar),
        address_bar,
        TRUE, TRUE, 2
    );

    gtk_box_pack_start(
        GTK_BOX(toolbar),
        go_button,
        FALSE, FALSE, 2
    );


    /* Content manager */
    content_manager =
        webkit_user_content_manager_new();


    /* Browser view */
    webview =
        webkit_web_view_new_with_user_content_manager(
            content_manager
        );


    /* Enable zoom events */
    gtk_widget_add_events(
        webview,
        GDK_SCROLL_MASK | GDK_SMOOTH_SCROLL_MASK
    );

    g_signal_connect(
        webview,
        "scroll-event",
        G_CALLBACK(handle_scroll),
        NULL
    );


    /* Assemble window */
    gtk_box_pack_start(
        GTK_BOX(main_box),
        toolbar,
        FALSE, FALSE, 3
    );

    gtk_box_pack_start(
        GTK_BOX(main_box),
        webview,
        TRUE, TRUE, 0
    );

    gtk_container_add(
        GTK_CONTAINER(window),
        main_box
    );


    /* Connect signals */
    g_signal_connect(
        go_button,
        "clicked",
        G_CALLBACK(navigate),
        NULL
    );

    g_signal_connect(
        address_bar,
        "activate",
        G_CALLBACK(navigate),
        NULL
    );

    g_signal_connect(
        back_button,
        "clicked",
        G_CALLBACK(go_back),
        NULL
    );

    g_signal_connect(
        forward_button,
        "clicked",
        G_CALLBACK(go_forward),
        NULL
    );

    g_signal_connect(
        reload_button,
        "clicked",
        G_CALLBACK(reload_page),
        NULL
    );

    g_signal_connect(
        webview,
        "notify::uri",
        G_CALLBACK(update_address),
        NULL
    );


    /* Show browser */
    gtk_widget_show_all(window);


    /* Initialize AdBlock */
    adblock_init(
        WEBKIT_WEB_VIEW(webview),
        content_manager
    );
}


/* =====================================
   PROGRAM ENTRY POINT
   ===================================== */

int main(int argc, char **argv)
{
    GtkApplication *app;
    int status;

    app = gtk_application_new(
        "com.example.mybrowser",
        G_APPLICATION_DEFAULT_FLAGS
    );

    g_signal_connect(
        app,
        "activate",
        G_CALLBACK(activate),
        NULL
    );

    status = g_application_run(
        G_APPLICATION(app),
        argc,
        argv
    );

    g_object_unref(app);

    return status;
}

