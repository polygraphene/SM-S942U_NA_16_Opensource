load(":fs/smb/client/modules.bzl", register_cifs = "register_modules")

def register_modules(registry):
    register_cifs(registry)

