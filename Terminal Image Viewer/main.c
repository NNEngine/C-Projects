#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

#define MIN 0
#define MAX 255

struct Image{
	int rows;
	int cols;
	uint8_t *img;
};

struct Image *createImage(int rows, int cols){
	struct Image *newImage = malloc(sizeof(struct Image));
	if(!newImage) return NULL;

	newImage->rows = rows;
	newImage->cols = cols;

	newImage->img = malloc(rows * cols * sizeof(uint8_t));
	if(!newImage->img){
		free(newImage);
		return NULL;
	}

	int min = MIN, max = MAX;
	for (int i = 0; i < newImage->rows; i++){
		for(int j = 0;j < newImage->cols; j++){
			int num = min + rand() % (max - min + 1);
			newImage->img[i * newImage->cols + j] = (uint8_t)num;
		}
	}
	return newImage;
}

void freeImage(struct Image *image){
	if (image){
		free(image->img);
		free(image);
	}
}

void printImageTerminal(struct Image *image){
    if(!image || !image->img) return;

    const char gradient[]="`.-:*+%@#";
    const int levels=sizeof(gradient)-1;

    putchar('\n');
    for(int i=0;i<image->rows;i++){
        for(int j=0;j<image->cols;j++){
            uint8_t pixel=image->img[i*image->cols+j];
            int index=(pixel*levels)/256;
            putchar(gradient[index]);
        }
        putchar('\n');
    }
}

double sizeOfImageKB(struct Image *image){
	if (!image || !image->img) return 0.0;
    size_t bytes = (size_t)image->rows * image->cols * sizeof(uint8_t);
    return (double)bytes / 1024.0;
}

int saveImagePGM(const char *filename, struct Image *image){
	// Binary PGM (P5)
    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        perror("Failed to open file");
        return -1;
    }

    fprintf(fp, "P5\n");
    fprintf(fp, "%d %d\n", image->cols, image->rows);
    fprintf(fp, "255\n");

    fwrite(image->img, sizeof(uint8_t),image->rows * image->cols, fp);
    fclose(fp);
    return 0;
}

struct Image *loadImagePGM(const char *filename){
    FILE *fp = fopen(filename,"rb");
    if(!fp){perror("Failed to open file");return NULL;}

    char magic[3];
    int cols,rows,maxval;

    if(fscanf(fp,"%2s",magic)!=1 || magic[0]!='P' || magic[1]!='5'){fclose(fp);return NULL;}
    if(fscanf(fp,"%d %d %d",&cols,&rows,&maxval)!=3){fclose(fp);return NULL;}
    if(cols<=0 || rows<=0 || maxval!=255){fclose(fp);return NULL;}

    fgetc(fp);

    struct Image *image=malloc(sizeof(struct Image));
    if(!image){fclose(fp); return NULL;}

    image->rows=rows;
    image->cols=cols;

    size_t size=(size_t)rows*cols;

    image->img=malloc(size);
    if(!image->img){free(image);fclose(fp);return NULL;}

    if(fread(image->img,1,size,fp)!=size){freeImage(image);fclose(fp);return NULL;}

    fclose(fp);
    return image;
}
struct Image *resizeImage(struct Image *image,int newRows,int newCols){
    if(!image || !image->img || newRows<=0 || newCols<=0)return NULL;

    struct Image *newImage=malloc(sizeof(struct Image));
    if(!newImage) return NULL;

    newImage->rows=newRows;
    newImage->cols=newCols;

    size_t size=(size_t)newRows*newCols;
    newImage->img=malloc(size);

    if(!newImage->img){
        free(newImage);
        return NULL;
    }

    double rowScale=(double)image->rows/newRows;
    double colScale=(double)image->cols/newCols;

    for(int i=0;i<newRows;i++){
        for(int j=0;j<newCols;j++){
            int srcRow=(int)(i*rowScale);
            int srcCol=(int)(j*colScale);
            newImage->img[i*newCols+j]=image->img[srcRow*image->cols+srcCol];
        }
    }

    return newImage;
}
int str_to_num(const char *str){
    if(!str || !*str) return -1;

    int num=0;
    while(*str){
        if(*str<'0' || *str>'9') return -1;
        int digit=*str-'0';
        if(num>(0x7fffffff-digit)/10) return -1;
        num=num*10+digit;
        str++;
    }
    return num;
}

int main(int argc,char *argv[]){
    if(argc<2){printf("Enter Image Path\n");return 1;}

    struct Image *img=loadImagePGM(argv[1]);
    if(!img){printf("Failed to load image\n");return 1;}

    int width=32;
    int height=64;

    if(argc==4){
        width=str_to_num(argv[2]);
        height=str_to_num(argv[3]);

        if(width<=0 || height<=0){
            printf("Invalid dimensions\n");
            freeImage(img);
            return 1;
        }
    }else if(argc!=2){
        printf("Usage: %s <image.pgm> [width height]\n",argv[0]);
        freeImage(img);
        return 1;
    }

    struct Image *resize_img=resizeImage(img,width,height);
    if(!resize_img){
        printf("Failed to resize image\n");
        freeImage(img);
        return 1;
    }

    printImageTerminal(resize_img);

    freeImage(resize_img);
    freeImage(img);

    return 0;
}
