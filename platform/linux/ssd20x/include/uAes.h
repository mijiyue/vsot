/**
 * rijndael-alg-fst.h
 *
 * @version 3.0 (December 2000)
 *
 * Optimised ANSI C code for the Rijndael cipher (now AES)
 *
 * @author Vincent Rijmen <vincent.rijmen@esat.kuleuven.ac.be>
 * @author Antoon Bosselaers <antoon.bosselaers@esat.kuleuven.ac.be>
 * @author Paulo Barreto <paulo.barreto@terra.com.br>
 *
 * This code is hereby placed in the public domain.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHORS ''AS IS'' AND ANY EXPRESS
 * OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHORS OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef _U_AES_H
#define _U_AES_H

#include "coreBaseTypes.h"


#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief aes加密接口.
 * @param keyMaterial 密钥 最大长度64.
 * @param src 源字符串指针. 
 * @param len 源字符串长度. 
 * @param dst 目的指针. 
 * @return 返回加密之后的长度.
 */
int32_t uAesEncrypt(uint8_t *keyMaterial, char *src, int32_t len, char *dst);

/**
 * @brief aes解密接口.
 * @param keyMaterial 密钥 最大长度64.
 * @param src 源字符串指针. 
 * @param len 源字符串长度. 
 * @param dst 目的指针. 
 * @return 返回解密之后的长度.
 */
int32_t uAesDecrypt(uint8_t *keyMaterial, char *src, int32_t len, char *dst);
#ifdef __cplusplus
}
#endif

#endif /* _U_AES_H */
