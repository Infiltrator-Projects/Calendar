// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 1993-2026 Shannon Smith

/*
 * Native Calendar About helper.
 *
 * The Cinnamon applet owns the panel popup, but About follows the suite-wide
 * native GTK contract used by System Monitor.  Running it out of process keeps
 * the shell free of an additional modal/input grab.  --print-metadata remains
 * intentionally headless for release and package qualification.
 */

#include <glib-object.h>
#include <infiltratr/core.h>
#include <stdio.h>

#include "project-info.h"

/*
 * GTK 3 has a stable C ABI. Keep the two types opaque and let GObject
 * set the public GtkAboutDialog properties. This avoids GTK development
 * headers and their HarfBuzz/ICU development dependencies. The package
 * still links libgtk-3.so.0 normally so dpkg records the runtime dependency.
 */
typedef struct _GtkWidget GtkWidget;
typedef struct _GtkDialog GtkDialog;

extern void gtk_init(int *argc, char ***argv);
extern GtkWidget *gtk_about_dialog_new(void);
extern gint gtk_dialog_run(GtkDialog *dialog);
extern void gtk_widget_destroy(GtkWidget *widget);

int
main(int argc,
     char **argv)
{
    const InfiltratrProjectInfo *info = calendar_project_info();
    g_autofree char *author = NULL;
    g_autofree char *comments = NULL;
    const char *authors[2];
    GtkWidget *widget;

    if (argc == 2 && infiltratr_string_equal(argv[1], "--print-metadata"))
        return infiltratr_project_info_print(stdout, info);

    if (argc != 1) {
        g_printerr("Usage: %s [--print-metadata]\n", argv[0]);
        return 2;
    }

    gtk_init(&argc, &argv);

    author = g_strdup_printf("%s — Author and project maintainer", info->author);
    comments = g_strdup_printf("%s\n\nBuild: %s",
                               info->comments,
                               infiltratr_build_profile_label(info->build_profile));
    authors[0] = author;
    authors[1] = NULL;

    widget = gtk_about_dialog_new();
    g_object_set(widget,
                 "program-name", info->program_name,
                 "version", info->version,
                 "comments", comments,
                 "authors", authors,
                 "website", info->website,
                 "website-label", "Website",
                 "copyright", info->copyright_text,
                 "license",
                 "Calendar is free software licensed under the GNU General Public "
                 "License version 3 or, at your option, any later version "
                 "(GPL-3.0-or-later).\n\n"
                 "See LICENSE in the source package for the complete licence text.",
                 "wrap-license", TRUE,
                 "logo-icon-name", info->icon_name,
                 "title", "About Calendar",
                 NULL);
    (void)gtk_dialog_run((GtkDialog *)widget);
    gtk_widget_destroy(widget);
    return 0;
}
