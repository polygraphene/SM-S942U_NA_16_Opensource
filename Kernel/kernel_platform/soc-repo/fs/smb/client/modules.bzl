def register_modules(registry):

    registry.register(
        name = "fs/smb/client/cifs",
        out = "cifs.ko",
        config = "CONFIG_CIFS",
        srcs = [
            "fs/smb/client/asn1.c",
            "fs/smb/client/cached_dir.c",
            "fs/smb/client/cifs_debug.c",
            "fs/smb/client/cifs_unicode.c",
            "fs/smb/client/cifsacl.c",
            "fs/smb/client/cifsencrypt.c",
            "fs/smb/client/cifsfs.c",
            "fs/smb/client/connect.c",
            "fs/smb/client/dir.c",
            "fs/smb/client/file.c",
            "fs/smb/client/inode.c",
            "fs/smb/client/link.c",
            "fs/smb/client/misc.c",
            "fs/smb/client/readdir.c",
            "fs/smb/client/transport.c",

            # SMB2/3 common
            "fs/smb/client/smb2ops.c",
            "fs/smb/client/smb2pdu.c",
            "fs/smb/client/smb2transport.c",
            "fs/smb/client/smb2file.c",
            "fs/smb/client/smb2inode.c",
            "fs/smb/client/smb2maperror.c",
            "fs/smb/client/smb2misc.c",

            # Utilities
            "fs/smb/client/dns_resolve.c",
            "fs/smb/client/smbencrypt.c",
            "fs/smb/client/trace.c",
            "fs/smb/client/netlink.c",
            "fs/smb/client/unc.c",
            "fs/smb/client/ioctl.c",
            "fs/smb/client/namespace.c",
            "fs/smb/client/netmisc.c",
            "fs/smb/client/sess.c",
            "fs/smb/client/export.c",
            "fs/smb/client/fs_context.c",
            "fs/smb/client/reparse.c",
            "fs/smb/client/nterr.c",
            "fs/smb/client/winucase.c",

            # Headers
            "fs/smb/client/cached_dir.h",
            "fs/smb/client/cifsacl.h",
            "fs/smb/client/cifsfs.h",
            "fs/smb/client/cifsglob.h",
            "fs/smb/client/cifspdu.h",
            "fs/smb/client/cifsproto.h",
            "fs/smb/client/cifs_debug.h",
            "fs/smb/client/cifs_fs_sb.h",
            "fs/smb/client/cifs_ioctl.h",
            "fs/smb/client/cifs_spnego.h",
            "fs/smb/client/cifs_swn.h",
            "fs/smb/client/cifs_unicode.h",
            "fs/smb/client/compress.h",
            "fs/smb/client/dns_resolve.h",
            "fs/smb/client/fscache.h",
            "fs/smb/client/fs_context.h",
            "fs/smb/client/netlink.h",
            "fs/smb/client/nterr.h",
            "fs/smb/client/ntlmssp.h",
            "fs/smb/client/reparse.h",
            "fs/smb/client/rfc1002pdu.h",
            "fs/smb/client/smb2glob.h",
            "fs/smb/client/smb2pdu.h",
            "fs/smb/client/smb2proto.h",
            "fs/smb/client/smbdirect.h",
            "fs/smb/client/smberr.h",
            "fs/smb/client/trace.h",
            "fs/smb/common/arc4.h",
            "fs/smb/common/md4.h",
            "fs/smb/common/smb2pdu.h",
            "fs/smb/common/smb2status.h",
            "fs/smb/common/smbacl.h",
            "fs/smb/common/smbfsctl.h",
         ] + [ "fs/smb/client/cifs_spnego_negtokeninit.asn1.c",
               "fs/smb/client/cifs_spnego_negtokeninit.asn1.h",
         ] + [ "fs/nls/nls_ucs2_data.h",
               "fs/nls/nls_ucs2_utils.h",
         ],
        conditional_srcs = {
            "CONFIG_CIFS_DFS_UPCALL": {
                True: [
                    # do not sort
                    "fs/smb/client/dfs.c",
                    "fs/smb/client/dfs_cache.c",
                ],
            },
            "CONFIG_CIFS_FSCACHE": {
                True: [
                    # do not sort
                    "fs/smb/client/fscache.c",
                ],
            },
            "CONFIG_CIFS_SMB_DIRECT": {
                True: [
                    # do not sort
                    "fs/smb/client/smbdirect.c",
                ],
            },
            "CONFIG_CIFS_ROOT": {
                True: [
                    # do not sort
                    "fs/smb/client/cifsroot.c",
                ],
            },
            "CONFIG_CIFS_XATTR": {
                True: [
                    # do not sort
                    "fs/smb/client/xattr.c",
                ],
            },
            "CONFIG_CIFS_ALLOW_INSECURE_LEGACY": {
                True: [
                    # do not sort
                    "fs/smb/client/smb1ops.c",
                    "fs/smb/client/cifssmb.c",
                ],
            },
            "CONFIG_SEC_BUILD_VARIANT_USER": {
                True: [
                    "//soc-repo:cifs_arc4_stripped",
                    "//soc-repo:cifs_md4_stripped",
                    "//soc-repo:nls_ucs2_utils_stripped",
                ],
            },
            "CONFIG_SEC_BUILD_VARIANT_USERDEBUG": {
                True: [
                    "//soc-repo:cifs_arc4_stripped",
                    "//soc-repo:cifs_md4_stripped",
                    "//soc-repo:nls_ucs2_utils_stripped",
                ],
            },
        },
        deps = [
            # do not sort
            "fs/netfs/netfs",
            "net/dns_resolver/dns_resolver",
       ],
    )
