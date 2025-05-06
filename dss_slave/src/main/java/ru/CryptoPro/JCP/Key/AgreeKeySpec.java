// Source code is decompiled from a .class file using FernFlower decompiler.
package ru.CryptoPro.JCP.Key;

import java.security.InvalidKeyException;
import java.security.KeyManagementException;
import java.security.NoSuchAlgorithmException;
import java.util.Arrays;
import javax.security.auth.DestroyFailedException;
import ru.CryptoPro.JCP.Digest.AbstractGostDigest;
import ru.CryptoPro.JCP.Digest.GostDigest;
import ru.CryptoPro.JCP.Digest.GostDigest2012_256;
import ru.CryptoPro.JCP.Digest.GostDigest2012_512;
import ru.CryptoPro.JCP.Random.RandomInterface;
import ru.CryptoPro.JCP.params.CryptParamsInterface;
import ru.CryptoPro.JCP.params.DigestParamsSpec;
import ru.CryptoPro.JCP.params.OID;
import ru.CryptoPro.JCP.params.ParamsInterface;
import ru.CryptoPro.JCP.tools.Array;

public class AgreeKeySpec implements SecretKeyInterface {
    private cl_3 a = null;
    private CryptParamsInterface b = null;
    private DigestParamsSpec c = null;
    private OID d = null;

    public static ThreadLocal<byte[]> lastData = new ThreadLocal<>();

    public AgreeKeySpec(byte[] var1, CryptParamsInterface var2, ParamsInterface var3, OID var4) throws KeyManagementException {
        if (!(var3 instanceof DigestParamsSpec)) {
            throw new IllegalArgumentException();
        } else {
            this.c = (DigestParamsSpec)var3;
            this.d = var4;
            this.b = var2;
            this.a(var1);
        }
    }

    public AgreeKeySpec(AgreeKeySpec var1) throws InvalidKeyException, KeyManagementException {
        this.b = var1.b;
        if (var1.a != null) {
            this.a = var1.a.a((RandomInterface)null);
        }

        this.c = var1.c;
        this.d = var1.d;
    }

    private void a(byte[] var1) throws KeyManagementException {
        lastData.set(var1.clone());
        int[] var2 = Array.toIntArray(var1);

        try {
            this.a = new cl_3(var2, (RandomInterface)null);
        } finally {
            Array.clear(var2);
        }

    }

    public static SecretKeyInterface getSpec(AgreeKeySpec var0, String var1) throws InvalidKeyException, KeyManagementException, NoSuchAlgorithmException {
        Object var3 = null;
        int[] var4 = null;
        byte[] var5 = null;

        try {
            var4 = var0.a.f((RandomInterface)null);
            var5 = Array.toByteArray(var4);
            Object var2;
            boolean var6;
            NoSuchAlgorithmException var9;
            switch (var1) {
                case "GOST28147":
                    if (!var0.c.getOID().equals(DigestParamsSpec.OID_Gost2012_256) && !var0.c.getOID().equals(DigestParamsSpec.OID_Gost2012_512)) {
                        var2 = new GostDigest();
                        ((AbstractGostDigest)var2).reset(var0.d);
                    } else {
                        var2 = new GostDigest2012_256();
                    }

                    ((AbstractGostDigest)var2).update(var5);
                    var3 = new SecretKeySpec(((AbstractGostDigest)var2).digest(), var0.b);
                    break;
                case "SYMMETRIC512":
                    GostDigest2012_512 var13 = new GostDigest2012_512();
                    var13.update(var5);
                    var3 = new Symmetric512KeySpec(var13.digest());
                    break;
                case "GOST3412_2015_M":
                    if (var0.c.getOID().equals(DigestParamsSpec.OID_Gost2012_256)) {
                        var2 = new GostDigest2012_256();
                        var6 = false;
                    } else {
                        if (!var0.c.getOID().equals(DigestParamsSpec.OID_Gost2012_512)) {
                            var9 = new NoSuchAlgorithmException();
                            throw var9;
                        }

                        var2 = new GostDigest2012_512();
                        var6 = true;
                    }

                    ((AbstractGostDigest)var2).update(var5);
                    var3 = new MagmaKExp15KeySpec(((AbstractGostDigest)var2).digest(), var6);
                    break;
                case "GOST3412_2015_K":
                    if (var0.c.getOID().equals(DigestParamsSpec.OID_Gost2012_256)) {
                        var2 = new GostDigest2012_256();
                        var6 = false;
                    } else {
                        if (!var0.c.getOID().equals(DigestParamsSpec.OID_Gost2012_512)) {
                            var9 = new NoSuchAlgorithmException();
                            throw var9;
                        }

                        var2 = new GostDigest2012_512();
                        var6 = true;
                    }

                    ((AbstractGostDigest)var2).update(var5);
                    var3 = new KuznechikKExp15KeySpec(((AbstractGostDigest)var2).digest(), var6);
            }
        } finally {
            if (var4 != null) {
                Arrays.fill(var4, 0);
            }

            if (var5 != null) {
                Arrays.fill(var5, (byte)0);
            }

        }

        return (SecretKeyInterface)var3;
    }

    public void clear() {
        if (this.a != null) {
            this.a.c();
        }

    }

    public void destroy() throws DestroyFailedException {
        this.clear();
    }

    public boolean isDestroyed() {
        return false;
    }

    public Object clone() throws CloneNotSupportedException {
        try {
            return new AgreeKeySpec(this);
        } catch (Exception var3) {
            CloneNotSupportedException var2 = new CloneNotSupportedException(var3.getMessage());
            var2.initCause(var3);
            throw var2;
        }
    }

    public ParamsInterface getParams() {
        return this.b;
    }

    public void setParams(ParamsInterface var1) {
        if (var1 instanceof CryptParamsInterface) {
            this.b = (CryptParamsInterface)var1;
        } else {
            throw new IllegalArgumentException();
        }
    }

    public void imita(int[] var1, CryptParamsInterface var2) throws InvalidKeyException {
        throw new UnsupportedOperationException();
    }

    public void imita(int[] var1, byte[] var2, int var3, int var4, CryptParamsInterface var5) throws InvalidKeyException {
        throw new UnsupportedOperationException();
    }

    public void encrypt(int var1, int[] var2, int[] var3, CryptParamsInterface var4) throws InvalidKeyException {
        throw new UnsupportedOperationException();
    }

    public void decrypt(int var1, int[] var2, int[] var3, CryptParamsInterface var4) throws InvalidKeyException {
        throw new UnsupportedOperationException();
    }

    public void encrypt(int var1, byte[] var2, int var3, byte[] var4, int var5, int var6, int[] var7, CryptParamsInterface var8) throws InvalidKeyException {
        throw new UnsupportedOperationException();
    }

    public void decrypt(int var1, byte[] var2, int var3, byte[] var4, int var5, int var6, int[] var7, CryptParamsInterface var8) throws InvalidKeyException {
        throw new UnsupportedOperationException();
    }

    public byte[] getIV() {
        throw new UnsupportedOperationException();
    }

    public void setIVLen(int var1) {
        throw new UnsupportedOperationException();
    }

    public byte[] wrap(SecretKeyInterface var1, int[] var2, CryptParamsInterface var3, boolean var4, boolean var5) throws InvalidKeyException {
        throw new UnsupportedOperationException();
    }

    public byte[] wrap(SecretKeyInterface var1, byte[] var2, CryptParamsInterface var3) throws InvalidKeyException {
        throw new UnsupportedOperationException();
    }

    public SecretKeyInterface unwrap(byte[] var1, int[] var2, CryptParamsInterface var3, boolean var4, boolean var5) throws InvalidKeyException, KeyManagementException {
        throw new UnsupportedOperationException();
    }

    public SecretKeyInterface unwrap(byte[] var1, String var2, byte[] var3, CryptParamsInterface var4) throws InvalidKeyException, KeyManagementException {
        throw new UnsupportedOperationException();
    }

    public void changeKey(CryptParamsInterface var1) throws InvalidKeyException {
        throw new UnsupportedOperationException();
    }

    public MasterKeyInterface preHashMaster(byte[] var1, byte[] var2, boolean var3) throws InvalidKeyException, KeyManagementException {
        throw new UnsupportedOperationException();
    }

    public MasterKeyInterface preHashMaster(byte[] var1, boolean var2) throws InvalidKeyException, KeyManagementException {
        throw new UnsupportedOperationException();
    }

    public void methodGOSTR3411PRF(byte[][] var1, byte[] var2, boolean var3) throws InvalidKeyException {
        throw new UnsupportedOperationException();
    }

    public void diversKey(byte[] var1) throws InvalidKeyException {
        throw new UnsupportedOperationException();
    }

    public void diversKey2012(byte[] var1) throws InvalidKeyException {
        throw new UnsupportedOperationException();
    }

    public boolean updateTLSKey(long var1, int var3) throws InvalidKeyException {
        throw new UnsupportedOperationException();
    }

    public SecretKeyInterface getWorkKey() {
        return null;
    }
}
