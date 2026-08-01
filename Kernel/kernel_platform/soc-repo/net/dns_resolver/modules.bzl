def register_modules(registry):

    registry.register(
        name = "net/dns_resolver/dns_resolver",
        out = "dns_resolver.ko",
        config = "CONFIG_DNS_RESOLVER",
        srcs = [
            # Sources
            "net/dns_resolver/dns_query.c",
            "net/dns_resolver/dns_key.c",

            # Headers (keep for build graph completeness)
            "net/dns_resolver/internal.h",
        ],
        conditional_srcs = {
            # no conditionals
        },
        deps = [
            # do not sort
        ],
    )
