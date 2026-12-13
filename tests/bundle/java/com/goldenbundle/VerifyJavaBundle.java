// Manual verifier for the C++ -> Java direction of the save-format contract.
//
// test_bundle_golden.cpp --emit <file> writes a blob authored by the C++
// layer (our JSON writer, our gzip container). This program loads it with the
// REAL, unmodified com.watabou.utils.Bundle and asserts every fixture value
// using the same verifier GenJavaBundle used for its own output. If it
// prints OK, a save written by the port loads in the reference
// implementation with identical meaning.
//
// Not part of any automated run: it needs the C++ binary's --emit output and
// a JDK, neither of which CI guarantees. See tests/bundle/java/README.md.
package com.goldenbundle;

import com.watabou.utils.Bundle;

import java.io.ByteArrayInputStream;
import java.nio.file.Files;
import java.nio.file.Paths;

public class VerifyJavaBundle {

    public static void main(String[] args) throws Exception {
        if (args.length < 1) {
            System.err.println("usage: VerifyJavaBundle <blob-written-by"
                    + "-test_bundle_golden --emit>");
            System.exit(2);
        }
        byte[] bytes = Files.readAllBytes(Paths.get(args[0]));
        Bundle b = Bundle.read(new ByteArrayInputStream(bytes));
        GenJavaBundle.verify(b);
        System.out.println("OK: C++-written blob (" + bytes.length
                + " bytes) loads in the real Bundle with every fixture value");
    }
}
