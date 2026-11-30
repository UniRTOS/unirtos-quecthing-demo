/** @file gnss_fix.c @brief Validate real RMC/GGA and convert degrees/minutes.
 * No generated positions. V/no-fix is retained for status reporting, separately
 * from the last real position. Latitude/longitude zero remain legitimate values.
 */
#include "gnss_fix.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static int hex(char c)
{
    if (c >= '0' && c <= '9') return c-'0';
    if (c >= 'A' && c <= 'F') return c-'A'+10;
    if (c >= 'a' && c <= 'f') return c-'a'+10;
    return -1;
}

static int number(const char *text, double *out)
{
    char *end;
    const char *p = text;
    unsigned dots = 0, digits = 0;
    if (*p == '-') ++p;
    for (; *p; ++p)
    {
        if (*p == '.') { if (++dots > 1) return 0; }
        else if (*p >= '0' && *p <= '9') ++digits;
        else return 0;
    }
    if (!digits) return 0;
    *out = strtod(text, &end);
    return *end == '\0' && isfinite(*out);
}

static int coordinate(const char *text, const char *side, int latitude, double *out)
{
    double raw, degrees, minutes, limit = latitude ? 90.0 : 180.0;
    if (strlen(side) != 1 || !number(text, &raw) || raw < 0) return 0;
    if (latitude ? (*side != 'N' && *side != 'S') : (*side != 'E' && *side != 'W')) return 0;
    degrees = floor(raw/100.0);
    minutes = raw-degrees*100.0;
    if (minutes >= 60.0 || degrees > limit || (degrees == limit && minutes != 0)) return 0;
    *out = degrees+minutes/60.0;
    if (*side == 'S' || *side == 'W') *out = -*out;
    return 1;
}

static int hms(const char *text)
{
    unsigned i;
    if (strlen(text) < 6) return 0;
    for (i=0; i<6; ++i) if (text[i] < '0' || text[i] > '9') return 0;
    if ((text[0]-'0')*10+text[1]-'0' > 23 ||
        (text[2]-'0')*10+text[3]-'0' > 59 ||
        (text[4]-'0')*10+text[5]-'0' > 60) return 0;
    if (text[6] && text[6] != '.') return 0;
    if (text[6]=='.' && !text[7]) return 0;
    for (i=7; text[6] && text[i]; ++i) if (text[i] < '0' || text[i] > '9') return 0;
    return 1;
}

static int utc(const char *time, const char *date, char output[21])
{
    static const int days[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    unsigned i;
    int day, month, year, maximum;
    if (!hms(time) || strlen(date) != 6) return 0;
    for (i=0; i<6; ++i) if (date[i]<'0' || date[i]>'9') return 0;
    day=(date[0]-'0')*10+date[1]-'0'; month=(date[2]-'0')*10+date[3]-'0';
    year=(date[4]-'0')*10+date[5]-'0'; year += year >= 80 ? 1900 : 2000;
    if (month<1 || month>12) return 0;
    maximum=days[month]+(month==2 && year%4==0 && (year%100!=0 || year%400==0));
    if (day<1 || day>maximum) return 0;
    snprintf(output,21,"%04d-%02d-%02dT%c%c:%c%c:%c%cZ",year,month,day,
             time[0],time[1],time[2],time[3],time[4],time[5]);
    return 1;
}

void gnss_fix_reset(gnss_fix_t *fix) { memset(fix,0,sizeof(*fix)); }

void gnss_fix_invalidate(gnss_fix_t *fix)
{
    gnss_last_fix_t last=fix->last;
    memset(fix,0,sizeof(*fix));
    fix->last=last;
}

/* Called by the worker so a tick wrap cannot make a weeks-old position young. */
void gnss_fix_advance(gnss_fix_t *fix, uint32_t now_ms)
{
    uint32_t elapsed=now_ms-fix->last.age_tick;
    if ((uint32_t)(now_ms-fix->received_ms)>GNSS_MAX_AGE_MS) fix->valid=0;
    if ((uint32_t)(now_ms-fix->nofix_rmc_ms)>GNSS_MAX_AGE_MS) fix->nofix_rmc[0]='\0';
    if ((uint32_t)(now_ms-fix->nofix_gga_ms)>GNSS_MAX_AGE_MS) fix->nofix_gga[0]='\0';
    if (!fix->last.available) return;
    fix->last.age_ms=elapsed>UINT32_MAX-fix->last.age_ms ? UINT32_MAX : fix->last.age_ms+elapsed;
    fix->last.age_tick=now_ms;
}

int gnss_fix_feed(gnss_fix_t *fix, const char *line, uint32_t received_ms)
{
    char buffer[GNSS_LINE_CAP], *fields[24], *p, *star;
    unsigned sum=0, count=1, i;
    size_t length=strlen(line);
    double value;
    if (length < 10 || length >= sizeof(buffer) || line[0]!='$') return 0;
    memcpy(buffer,line,length+1);
    star=strchr(buffer,'*');
    if (!star || strlen(star)!=3 || hex(star[1])<0 || hex(star[2])<0) return 0;
    for (p=buffer+1;p<star;++p) sum ^= (unsigned char)*p;
    if (sum != (unsigned)(hex(star[1])*16+hex(star[2]))) return 0;
    *star='\0'; fields[0]=buffer+1;
    for (p=buffer+1;*p;++p) if (*p==',')
    {
        if (count>=24) return 0;
        *p='\0'; fields[count++]=p+1;
    }
    if (strlen(fields[0])!=5) return 0;
    for (i=0;i<2;++i) if (fields[0][i]<'A' || fields[0][i]>'Z') return 0;
    if (!strcmp(fields[0]+2,"RMC"))
    {
        fix->valid=0;
        fix->nofix_rmc[0]='\0';
        if (count>=10 && !strcmp(fields[2],"V"))
        {
            memcpy(fix->nofix_rmc,line,length+1); fix->nofix_rmc_ms=received_ms;
            return -1;
        }
        if (count<10 || strcmp(fields[2],"A")) return -1;
        if (count>12 && fields[12][0] && (strlen(fields[12])!=1 || !strchr("ADRF",fields[12][0]))) return -1;
        if (!coordinate(fields[3],fields[4],1,&fix->latitude) ||
            !coordinate(fields[5],fields[6],0,&fix->longitude) ||
            !utc(fields[1],fields[9],fix->utc)) return -1;
        fix->speed_valid=number(fields[7],&value) && value>=0 && value<=2000;
        if (fix->speed_valid) fix->speed_kph=value*1.852;
        memcpy(fix->rmc_time,fields[1],6); fix->rmc_time[6]='\0';
        memcpy(fix->rmc,line,length+1); fix->received_ms=received_ms;
        ++fix->sequence; if (!fix->sequence) ++fix->sequence;
        fix->valid=1;
        fix->last.available=1; fix->last.latitude=fix->latitude; fix->last.longitude=fix->longitude;
        memcpy(fix->last.utc,fix->utc,sizeof(fix->last.utc));
        fix->last.age_ms=0; fix->last.age_tick=received_ms;
        return 1;
    }
    if (!strcmp(fields[0]+2,"GGA"))
    {
        double latitude, longitude;
        fix->altitude_valid=fix->satellites_valid=0; fix->gga[0]='\0';
        fix->nofix_gga[0]='\0';
        if (count>=8 && !strcmp(fields[6],"0"))
        {
            memcpy(fix->nofix_gga,line,length+1); fix->nofix_gga_ms=received_ms;
            fix->valid=0; return -1;
        }
        /* Reject estimated/manual/simulated positions (qualities 6, 7, 8). */
        if (count<11 || !hms(fields[1]) || !number(fields[6],&value) || value<1 || value>5 || floor(value)!=value ||
            !coordinate(fields[2],fields[3],1,&latitude) || !coordinate(fields[4],fields[5],0,&longitude))
        { fix->valid=0; return -1; }
        fix->satellites_valid=number(fields[7],&value) && value>=0 && value<=99 && floor(value)==value;
        if (fix->satellites_valid) fix->satellites=(unsigned)value;
        fix->altitude_valid=!strcmp(fields[10],"M") && number(fields[9],&value) && value>=-1000 && value<=100000;
        if (fix->altitude_valid) fix->altitude=value;
        memcpy(fix->gga_time,fields[1],6); fix->gga_time[6]='\0';
        memcpy(fix->gga,line,length+1); fix->gga_ms=received_ms;
    }
    return 0;
}

void gnss_fix_snapshot(const gnss_fix_t *fix, uint32_t now_ms, gnss_fix_t *out)
{
    *out=*fix;
    gnss_fix_advance(out,now_ms);
    if ((uint32_t)(now_ms-fix->nofix_rmc_ms)>GNSS_MAX_AGE_MS) out->nofix_rmc[0]='\0';
    if ((uint32_t)(now_ms-fix->nofix_gga_ms)>GNSS_MAX_AGE_MS) out->nofix_gga[0]='\0';
    if (!fix->valid || (uint32_t)(now_ms-fix->received_ms)>GNSS_MAX_AGE_MS)
    { out->valid=out->altitude_valid=out->satellites_valid=out->speed_valid=0; out->rmc[0]=out->gga[0]='\0'; return; }
    if (strcmp(fix->rmc_time,fix->gga_time) || (uint32_t)(now_ms-fix->gga_ms)>GNSS_MAX_AGE_MS)
    { out->altitude_valid=out->satellites_valid=0; out->gga[0]='\0'; }
}


unsigned gnss_fix_report(const gnss_fix_t *view, char rmc[GNSS_LINE_CAP], char gga[GNSS_LINE_CAP])
{
    const char *r=view->valid ? view->rmc : view->nofix_rmc;
    const char *g=view->valid ? view->gga : view->nofix_gga;
    /* Do not combine a current valid fix with old invalid sentences, or vice versa. */
    strcpy(rmc,r); strcpy(gga,g);
    return (rmc[0]!=0)+(gga[0]!=0);
}
