#--------------------------------------------------------------------
# vertex_impl/util
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    crypto/MD5.cpp
    crypto/SHA1.cpp
    crypto/SHA256.cpp

    encode/base64.cpp

    time/datetime.cpp
)
