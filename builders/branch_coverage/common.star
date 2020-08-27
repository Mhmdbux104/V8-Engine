consoles = {
    "Main": "",
    "Ports": ".ports",
}
branches = ["br.stable", "br.beta"]

def in_console(console_name, *builders):
    def in_category(category_name, *builders):
        for builder in builders:
            for branch in branches:
                luci.console_view_entry(
                    console_view = branch + consoles[console_name],
                    builder = "ci.%s/%s" % (branch, builder),
                    category = category_name,
                )

    return in_category
