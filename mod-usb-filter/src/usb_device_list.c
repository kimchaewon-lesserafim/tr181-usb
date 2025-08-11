
#include <string.h>

#include <amxc/amxc_macros.h>
#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include "usb_device_list.h"
#include "helpers.h"

#define ME "usb-device-list" // TODO SMAES change tracezone names

static amxc_llist_t* usb_device_list = NULL;
static amxc_llist_t* allowed_usb_device_list = NULL;


static amxc_llist_t* get_list(list_type_t t) {
    amxc_llist_t* list = NULL;

    if(t == DEVICE) {
        list = usb_device_list;
    } else if(t == ALLOWED_DEVICE) {
        list = allowed_usb_device_list;
    }

    return list;
}

size_t usb_device_list_size(list_type_t t) {
    return amxc_llist_size(get_list(t));
}

void usb_device_list_init(list_type_t t) {
    amxc_llist_t* list = get_list(t);

    if(list == NULL) {
        if(t == DEVICE) {
            amxc_llist_new(&usb_device_list);
        } else if(t == ALLOWED_DEVICE) {
            amxc_llist_new(&allowed_usb_device_list);
        }
    }
}

void usb_device_list_clean(list_type_t t) {
    amxc_llist_t* list = get_list(t);
    when_false_trace(amxc_llist_size(list) == 0, exit, ERROR, "USB Device list should be emptied before cleaning it up.");

    amxc_llist_delete(&list, NULL);

exit:
    return;
}

static void usb_device_list_delete_item(amxc_llist_it_t* it) {
    usb_device_list_entry_t* entry = amxc_container_of(it, usb_device_list_entry_t, it);
    when_null(it, exit);
    amxc_llist_it_take(it);

    SAFE_DELETE(entry->alias);
    usb_device_clean(&(entry->device));
    SAFE_DELETE(entry);

exit:
    return;
}

usb_device_list_entry_t* usb_device_list_find(list_type_t t, const char* alias) {
    usb_device_list_entry_t* ret_ptr = NULL;

    when_str_empty(alias, exit);
    amxc_llist_for_each(it, get_list(t)) {
        usb_device_list_entry_t* entry = amxc_container_of(it, usb_device_list_entry_t, it);
        if(strcmp(alias, entry->alias) == 0) {
            ret_ptr = entry;
            break;
        }
    }

exit:
    return ret_ptr;
}

void usb_device_list_foreach(list_type_t t, usb_device_action_cb_t cb) {
    amxc_llist_for_each(it, get_list(t)) {
        usb_device_list_entry_t* entry = amxc_container_of(it, usb_device_list_entry_t, it);
        cb(t, entry);
    }
}

int usb_device_list_delete(list_type_t t, const char* alias) {
    int retval = -1;

    when_str_empty(alias, exit);
    amxc_llist_for_each(it, get_list(t)) {
        usb_device_list_entry_t* entry = amxc_container_of(it, usb_device_list_entry_t, it);
        if(strcmp(alias, entry->alias) == 0) {
            usb_device_list_delete_item(it);
            retval = 0;
            break;
        }
    }

exit:
    return retval;
}

usb_device_list_entry_t* usb_device_list_add(list_type_t t, amxc_var_t* args) {
    amxc_llist_t* list = get_list(t);
    usb_device_list_entry_t* entry = NULL;
    const char* alias = NULL;

    when_true_trace(amxc_var_is_null(args), exit, ERROR, "The given args parameter is invalid");
    alias = GET_CHAR(args, "Alias");
    when_null_trace(alias, exit, ERROR, "bad input alias value");

    when_false_trace(usb_device_list_find(t, alias) == NULL, exit, ERROR, "there is already a USB Device struct in the list");

    entry = (usb_device_list_entry_t*) calloc(1, sizeof(usb_device_list_entry_t));
    when_null_trace(entry, exit, ERROR, "Failed to execute calloc");

    entry->alias = strdup(alias);
    create_usb_device(&entry->device, args);

    amxc_llist_append(list, &(entry->it));

exit:
    return entry;
}