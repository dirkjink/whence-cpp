# Fingerprint

The fingerprint tells whether the inventory of third-party components
changed. It names the definition by which it was calculated, the schema:

```text
whence-v1:b5893902e4681426788235c9416e3bb5d4cf72b4e3899bd48327f542bad5b733
```

## Comparing

| Stored and new value | Meaning |
| --- | --- |
| equal | the inventory is the same |
| same schema, other digits | a component, its version, license, license text, recipe or patches changed |
| other schema | not comparable: calculate the stored value anew with the same version of whence |

It is a checksum, not a signature: it shows an accidental change, but
whoever can change the inventory can also calculate a new value.

## Schema `whence-v1` {#whence-v1}

The digits are the SHA-256, as 64 lowercase hexadecimal digits, of a text in
the encoding of the vcpkg files. The text has one line for each component,
sorted by name, each ended by a line feed:

```text
<name>|<version>|<license>|<license text>|<port files>
```

| Field | Content |
| --- | --- |
| name | name of the vcpkg port |
| version | `versionInfo` of the port, with the port version after a `#` |
| license | the SPDX expression in `licenseConcluded`; `see license text` if it is absent, `NONE` or `NOASSERTION` |
| license text | SHA-256 of the file `copyright` |
| port files | `<file>=<SHA-256>` for `portfile.cmake` and every `*.patch` and `*.diff` of the port, sorted by file name, joined by `;` |

Names are sorted by their bytes. vcpkg's build helpers (`vcpkg-*`) are left
out. Not covered are the ABI hash, which differs per compiler and triplet,
the homepage, the description and the location of the sources.

## A new schema {#new-schema}

A schema never changes after its release. Any change that gives another
value for the same installation, such as another field, order or separator,
gets the next name, `whence-v2`, with a section of its own here. The section
of the old schema stays, so that stored values can still be explained. The
release notes name the new schema.
