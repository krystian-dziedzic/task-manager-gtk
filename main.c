#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *
get_data_path(void)
{
    const char *dir = g_get_user_data_dir();
    char *app_dir = g_build_filename(dir, "task-manager-gtk", NULL);
    g_mkdir_with_parents(app_dir, 0755);
    char *path = g_build_filename(app_dir, "tasks.txt", NULL);
    g_free(app_dir);
    return path;
}

static void
save_tasks(GtkListBox *list)
{
    char *path = get_data_path();
    FILE *f = fopen(path, "w");
    g_free(path);
    if (!f)
    {
        return;
    }

    GtkWidget *row;
    for (row = GTK_WIDGET(gtk_widget_get_first_child(GTK_WIDGET(list)));
         row != NULL;
         row = gtk_widget_get_next_sibling(row))
    {
        GtkWidget *box = gtk_list_box_row_get_child(GTK_LIST_BOX_ROW(row));
        GtkWidget *check = gtk_widget_get_first_child(box);
        GtkWidget *label = gtk_widget_get_next_sibling(check);

        gboolean done = gtk_check_button_get_active(GTK_CHECK_BUTTON(check));
        const char *text = gtk_label_get_text(GTK_LABEL(label));
        fprintf(f, "%d|%s\n", done ? 1 : 0, text);
    }

    fclose(f);
}

static void remove_row(GtkButton *btn, gpointer user_data);
static void on_check_toggled(GtkCheckButton *check, gpointer user_data);

static GtkWidget *
make_row(GtkListBox *list, const char *text, gboolean done)
{
    GtkWidget *row_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_margin_start(row_box, 6);
    gtk_widget_set_margin_end(row_box, 6);
    gtk_widget_set_margin_top(row_box, 4);
    gtk_widget_set_margin_bottom(row_box, 4);

    GtkWidget *check = gtk_check_button_new();
    gtk_check_button_set_active(GTK_CHECK_BUTTON(check), done);

    GtkWidget *label = gtk_label_new(text);
    gtk_label_set_xalign(GTK_LABEL(label), 0.0);
    gtk_widget_set_hexpand(label, TRUE);
    if (done)
    {
        PangoAttrList *attrs = pango_attr_list_new();
        pango_attr_list_insert(attrs, pango_attr_strikethrough_new(TRUE));
        gtk_label_set_attributes(GTK_LABEL(label), attrs);
        pango_attr_list_unref(attrs);
    }

    GtkWidget *del_btn = gtk_button_new_from_icon_name("user-trash-symbolic");
    gtk_widget_add_css_class(del_btn, "flat");

    gtk_box_append(GTK_BOX(row_box), check);
    gtk_box_append(GTK_BOX(row_box), label);
    gtk_box_append(GTK_BOX(row_box), del_btn);

    gtk_list_box_append(list, row_box);
    GtkWidget *row = gtk_widget_get_parent(row_box);

    g_signal_connect(check, "toggled", G_CALLBACK(on_check_toggled), list);
    g_signal_connect(del_btn, "clicked", G_CALLBACK(remove_row), row);

    return row;
}

static void
on_check_toggled(GtkCheckButton *check, gpointer user_data)
{
    GtkListBox *list = GTK_LIST_BOX(user_data);
    GtkWidget *box = gtk_widget_get_parent(GTK_WIDGET(check));
    GtkWidget *label = gtk_widget_get_next_sibling(GTK_WIDGET(check));
    gboolean done = gtk_check_button_get_active(check);

    PangoAttrList *attrs = pango_attr_list_new();
    pango_attr_list_insert(attrs, pango_attr_strikethrough_new(done));
    gtk_label_set_attributes(GTK_LABEL(label), attrs);
    pango_attr_list_unref(attrs);

    save_tasks(list);
}

static void
remove_row(GtkButton *btn, gpointer user_data)
{
    GtkWidget *row = GTK_WIDGET(user_data);
    GtkWidget *list = gtk_widget_get_parent(row);
    gtk_list_box_remove(GTK_LIST_BOX(list), row);
    save_tasks(GTK_LIST_BOX(list));
}

static void
on_add_clicked(GtkButton *btn, gpointer user_data)
{
    GtkEntry *entry = GTK_ENTRY(user_data);
    GtkListBox *list = GTK_LIST_BOX(g_object_get_data(G_OBJECT(entry), "list"));

    const char *text = gtk_editable_get_text(GTK_EDITABLE(entry));
    if (text == NULL || text[0] == '\0')
    {
        return;
    }

    make_row(list, text, FALSE);
    gtk_editable_set_text(GTK_EDITABLE(entry), "");
    save_tasks(list);
}

static void
load_tasks(GtkListBox *list)
{
    char *path = get_data_path();
    FILE *f = fopen(path, "r");
    g_free(path);
    if (!f)
    {
        return;
    }

    char line[1024];
    while (fgets(line, sizeof(line), f))
    {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n')
        {
            line[len - 1] = '\0';
        }
        if (line[0] != '0' && line[0] != '1')
        {
            continue;
        }
        gboolean done = line[0] == '1';
        const char *text = line + 2; /* skip "N|" */
        if (strlen(line) >= 2 && line[1] == '|')
        {
            make_row(list, text, done);
        }
    }

    fclose(f);
}

static void
activate(GtkApplication *app, gpointer user_data)
{
    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Menedżer zadań");
    gtk_window_set_default_size(GTK_WINDOW(window), 420, 500);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_margin_start(root, 12);
    gtk_widget_set_margin_end(root, 12);
    gtk_widget_set_margin_top(root, 12);
    gtk_widget_set_margin_bottom(root, 12);
    gtk_window_set_child(GTK_WINDOW(window), root);

    GtkWidget *entry_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "Nowe zadanie...");
    gtk_widget_set_hexpand(entry, TRUE);
    GtkWidget *add_btn = gtk_button_new_from_icon_name("list-add-symbolic");
    gtk_box_append(GTK_BOX(entry_box), entry);
    gtk_box_append(GTK_BOX(entry_box), add_btn);
    gtk_box_append(GTK_BOX(root), entry_box);

    GtkWidget *scroll = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scroll, TRUE);
    GtkWidget *list = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(list), GTK_SELECTION_NONE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), list);
    gtk_box_append(GTK_BOX(root), scroll);

    g_object_set_data(G_OBJECT(entry), "list", list);
    g_signal_connect(add_btn, "clicked", G_CALLBACK(on_add_clicked), entry);
    g_signal_connect(entry, "activate", G_CALLBACK(on_add_clicked), entry);

    load_tasks(GTK_LIST_BOX(list));

    gtk_window_present(GTK_WINDOW(window));
}

int
main(int argc, char **argv)
{
    GtkApplication *app = gtk_application_new("com.krystiandziedzic.taskmanager",
                                               G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
